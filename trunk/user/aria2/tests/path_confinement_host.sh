#!/bin/sh
set -eu

ARIA2C=${1:?usage: path_confinement_host.sh /path/to/aria2c}
[ -x "$ARIA2C" ] || {
    echo "Aria2 path confinement regression: FAIL: aria2c is not executable" >&2
    exit 1
}

TMP_DIR=$(mktemp -d "${TMPDIR:-/tmp}/aria2-path-confinement.XXXXXX")
SERVER_PID=
ARIA2_PID=
cleanup()
{
    if [ -n "$ARIA2_PID" ]; then
        kill -INT "$ARIA2_PID" >/dev/null 2>&1 || true
        wait "$ARIA2_PID" 2>/dev/null || true
    fi
    if [ -n "$SERVER_PID" ]; then
        kill "$SERVER_PID" >/dev/null 2>&1 || true
        wait "$SERVER_PID" 2>/dev/null || true
    fi
    rm -rf "$TMP_DIR"
}
trap cleanup 0
trap 'exit 1' HUP INT TERM

fail()
{
    echo "Aria2 path confinement regression: FAIL: $*" >&2
    exit 1
}

mkdir -p "$TMP_DIR/configured-root" "$TMP_DIR/output" "$TMP_DIR/config"
exec 7<"$TMP_DIR/config"
exec 9<"$TMP_DIR/output"
PINNED_DIR=/proc/self/fd/9/.
PINNED_CONFIG=/proc/self/fd/7/
printf '%s\n' 'descriptor-pinned output regression' > "$TMP_DIR/source.bin"
dd if=/dev/zero of="$TMP_DIR/session-large.bin" bs=1024 count=256 2>/dev/null
printf 'dir=%s\n' "$TMP_DIR/configured-root" > "$TMP_DIR/aria2.conf"

# Avoid relying on Aria2 builds that disable the optional file:// protocol.
python3 -u - "$TMP_DIR" "$TMP_DIR/server.port" >"$TMP_DIR/server.log" 2>&1 <<'PY' &
import http.server
import os
import sys

root, port_file = sys.argv[1:]
os.chdir(root)

class QuietHandler(http.server.SimpleHTTPRequestHandler):
    def log_message(self, fmt, *args):
        pass

server = http.server.HTTPServer(("127.0.0.1", 0), QuietHandler)
with open(port_file, "w", encoding="ascii") as output:
    output.write(str(server.server_address[1]))
server.serve_forever()
PY
SERVER_PID=$!
attempt=0
while [ ! -s "$TMP_DIR/server.port" ]; do
    if ! kill -0 "$SERVER_PID" 2>/dev/null; then
        cat "$TMP_DIR/server.log" >&2
        fail "local HTTP fixture exited before becoming ready"
    fi
    attempt=$((attempt + 1))
    [ "$attempt" -lt 50 ] || fail "local HTTP fixture did not become ready"
    sleep 0.1
done
# Opening a FIFO through a pinned file path must fail instead of waiting
# for an unrelated reader. Regular files remain the only accepted leaf type.
ARIA2_SOURCE_DIR=$(dirname "$ARIA2C")
mkdir -p "$TMP_DIR/fifo-root"
cat > "$TMP_DIR/pinned-fifo-open.cc" <<'CPP'
#include "PinnedPath.h"
#include <cerrno>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

int main(int argc, char** argv)
{
    if (argc != 2) return 2;
    int root = open(argv[1], O_RDONLY | O_DIRECTORY);
    if (root < 0) return 3;
    if (dup2(root, 7) < 0) return 4;
    if (root != 7) close(root);
    if (mkfifoat(7, "special", 0600) < 0) return 5;

    errno = 0;
    int fd = aria2::pinnedpath::openFile(
        "/proc/self/fd/7/special", O_RDONLY, 0600, false);
    const int saved_errno = errno;
    if (fd >= 0) {
        close(fd);
        return 6;
    }
    return saved_errno == EINVAL ? 0 : 7;
}
CPP
g++ -std=c++11 -I "$ARIA2_SOURCE_DIR" \
    "$TMP_DIR/pinned-fifo-open.cc" -o "$TMP_DIR/pinned-fifo-open" || \
    fail "could not build the pinned FIFO-open regression probe"
if ! timeout 5 "$TMP_DIR/pinned-fifo-open" "$TMP_DIR/fifo-root"; then
    fail "pinned path open followed or blocked on a non-regular FIFO leaf"
fi

printf '%s\n' 'outside timestamp sentinel' > "$TMP_DIR/utime-sentinel"
printf '%s\n' 'pinned timestamp target' > "$TMP_DIR/config/utime-regular"
ln -s "$TMP_DIR/utime-sentinel" "$TMP_DIR/config/utime-link"
cat > "$TMP_DIR/pinned-utime.cc" <<'CPP'
#include "PinnedPath.h"
#include <cerrno>
#include <sys/stat.h>

int main(int argc, char** argv)
{
    if (argc != 4) return 2;
    struct stat before, after, regular;
    if (stat(argv[2], &before) < 0) return 3;

    errno = 0;
    if (aria2::pinnedpath::utimePath(argv[1], 1, 1) == 0 ||
        (errno != ELOOP && errno != EINVAL)) return 4;
    if (stat(argv[2], &after) < 0 ||
        before.st_mtime != after.st_mtime) return 5;

    if (aria2::pinnedpath::utimePath(argv[3], 1, 1) != 0) return 6;
    if (stat(argv[3], &regular) < 0 || regular.st_mtime != 1) return 7;
    return 0;
}
CPP
g++ -std=c++11 -I "$ARIA2_SOURCE_DIR" \
    "$TMP_DIR/pinned-utime.cc" -o "$TMP_DIR/pinned-utime" ||
    fail "could not build the pinned utime regression probe"
if ! "$TMP_DIR/pinned-utime" \
    "$PINNED_CONFIG"utime-link "$TMP_DIR/utime-sentinel" \
    "$PINNED_CONFIG"utime-regular; then
    fail "pinned utime followed a symlink or failed to update a regular file"
fi
[ -L "$TMP_DIR/config/utime-link" ] ||
    fail "pinned utime removed or replaced the symlink leaf"

printf '%s\n' 'descriptor timestamp race origin' > "$TMP_DIR/config/utime-race"
printf '%s\n' 'outside timestamp race sentinel' > "$TMP_DIR/utime-race-sentinel"
cat > "$TMP_DIR/pinned-utime-race.cc" <<'CPP'
#include <cerrno>
#include <fcntl.h>
#include <string>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

static int race_parent_fd = -1;
static std::string race_leaf;
static const char* race_external = nullptr;
static bool race_enabled = false;
static bool race_replaced = false;

static int injectedUtimensat(int dirfd, const char* path,
                             const struct timespec times[2], int flags);
static int injectedFutimens(int fd, const struct timespec times[2]);

#define utimensat injectedUtimensat
#define futimens injectedFutimens
#include "PinnedPath.h"
#undef futimens
#undef utimensat

static int replaceLeafWithExternalHardlink()
{
    if (!race_enabled || race_replaced) {
        errno = EALREADY;
        return -1;
    }
    if (unlinkat(race_parent_fd, race_leaf.c_str(), 0) < 0) {
        return -1;
    }
    if (linkat(AT_FDCWD, race_external, race_parent_fd,
               race_leaf.c_str(), 0) < 0) {
        return -1;
    }
    race_replaced = true;
    return 0;
}

static int injectedUtimensat(int dirfd, const char* path,
                             const struct timespec times[2], int flags)
{
    if (path && replaceLeafWithExternalHardlink() < 0) {
        return -1;
    }
    return ::utimensat(dirfd, path, times, flags);
}

static int injectedFutimens(int fd, const struct timespec times[2])
{
    if (replaceLeafWithExternalHardlink() < 0) {
        return -1;
    }
    return ::futimens(fd, times);
}

int main(int argc, char** argv)
{
    if (argc != 4) return 2;
    int root = open(argv[3], O_RDONLY | O_DIRECTORY);
    if (root < 0) return 3;
    if (dup2(root, 7) < 0) return 4;
    if (root != 7) close(root);

    if (aria2::pinnedpath::openParent(argv[1], false, race_parent_fd,
                                      race_leaf) != 0) return 5;
    int original = aria2::pinnedpath::openFile(
        argv[1], O_RDONLY, 0600, false);
    if (original < 0) return 6;

    struct stat sentinelBefore, sentinelAfter, originalAfter, linkedPath;
    if (stat(argv[2], &sentinelBefore) < 0) return 7;
    race_external = argv[2];
    race_enabled = true;
    const int updateResult = aria2::pinnedpath::utimePath(argv[1], 1, 1);
    race_enabled = false;
    if (updateResult != 0 || !race_replaced) return 8;

    if (fstat(original, &originalAfter) < 0 ||
        originalAfter.st_mtime != 1) return 9;
    if (stat(argv[2], &sentinelAfter) < 0 ||
        sentinelAfter.st_mtime != sentinelBefore.st_mtime ||
        sentinelAfter.st_size != sentinelBefore.st_size) return 10;
    if (stat(argv[1], &linkedPath) < 0 ||
        !S_ISREG(linkedPath.st_mode) || linkedPath.st_nlink != 2) return 11;

    close(original);
    close(race_parent_fd);
    return 0;
}
CPP
g++ -std=c++11 -I "$ARIA2_SOURCE_DIR" \
    "$TMP_DIR/pinned-utime-race.cc" -o "$TMP_DIR/pinned-utime-race" ||
    fail "could not build the pinned utime race regression probe"
if ! "$TMP_DIR/pinned-utime-race" \
    "$PINNED_CONFIG"utime-race "$TMP_DIR/utime-race-sentinel" \
    "$TMP_DIR/config"; then
    fail "managed utime followed a replaced leaf instead of updating its opened inode"
fi

# All File metadata accessors share fillStat(). Keep managed metadata on the
# descriptor-rooted fstatat(AT_SYMLINK_NOFOLLOW) path rather than stat(2).
python3 - "$ARIA2_SOURCE_DIR/File.cc" "$ARIA2_SOURCE_DIR/AbstractDiskWriter.cc" "$ARIA2_SOURCE_DIR/PinnedPath.h" <<'PY'
import sys

source = open(sys.argv[1], encoding="utf-8").read()

def function_body(signature):
    start = source.find(signature)
    if start < 0:
        raise SystemExit("missing metadata method: " + signature)
    opening = source.find("{", start)
    if opening < 0:
        raise SystemExit("missing function body: " + signature)
    depth = 0
    for index in range(opening, len(source)):
        if source[index] == "{":
            depth += 1
        elif source[index] == "}":
            depth -= 1
            if depth == 0:
                return source[opening:index + 1]
    raise SystemExit("unterminated function body: " + signature)

fill_stat = function_body("int File::fillStat(")
pinned_call = "pinnedpath::statFile(name_, &fstat)"
if pinned_call not in fill_stat or fill_stat.find(pinned_call) > fill_stat.find("a2stat("):
    raise SystemExit("managed fillStat does not use pinned no-follow metadata")
android_compat_guard = "!defined(__ANDROID__) && !defined(ANDROID)"
if android_compat_guard not in fill_stat:
    raise SystemExit("Android stat64 compatibility guard missing from File::fillStat")

is_file = function_body("bool File::isFile()")
if android_compat_guard not in is_file:
    raise SystemExit("Android stat64 compatibility guard missing from File::isFile")

methods = (
    "bool File::exists()",
    "bool File::exists(std::string& err)",
    "bool File::isFile()",
    "bool File::isDir()",
    "int64_t File::size()",
    "mode_t File::mode()",
    "Time File::getModifiedTime()",
)
for signature in methods:
    if "fillStat(fstat)" not in function_body(signature):
        raise SystemExit("metadata method bypasses fillStat: " + signature)
disk_writer_source = open(sys.argv[2], encoding="utf-8").read()
def disk_function_body(signature):
    start = disk_writer_source.find(signature)
    if start < 0:
        raise SystemExit("missing disk-writer helper: " + signature)
    opening = disk_writer_source.find("{", start)
    if opening < 0:
        raise SystemExit("missing disk-writer helper body: " + signature)
    depth = 0
    for index in range(opening, len(disk_writer_source)):
        if disk_writer_source[index] == "{":
            depth += 1
        elif disk_writer_source[index] == "}":
            depth -= 1
            if depth == 0:
                return disk_writer_source[opening:index + 1]
    raise SystemExit("unterminated disk-writer helper: " + signature)

download_opener = disk_function_body("int openPinnedDownloadFile(")
if '"/proc/self/fd/9/./"' not in download_opener:
    raise SystemExit("pinned download wrapper lost its fd9-only path prefix")
if "pinnedpath::openFile(filename, flags, OPEN_MODE, createDirs)" not in download_opener:
    raise SystemExit("pinned download wrapper bypasses the shared descriptor walker")
for duplicated_operation in ("openat(", "mkdirat(", "fstat(", "ftruncate(",
                             "util::make_fd_cloexec("):
    if duplicated_operation in download_opener:
        raise SystemExit("download wrapper duplicates walker operation: " +
                         duplicated_operation)
linux_pinned_guard = (
    "#if defined(__linux__) && !defined(__MINGW32__) && "
    "defined(O_NOFOLLOW) && defined(O_DIRECTORY)"
)
if disk_writer_source.count(linux_pinned_guard) != 3:
    raise SystemExit("AbstractDiskWriter pinned opener/call sites are not Linux-guarded")
print("Aria2 pinned download opener Linux platform guard: PASS")

print("Aria2 pinned download opener shared-walker routing: PASS")

pinned_path_source = open(sys.argv[3], encoding="utf-8").read()
if pinned_path_source.count("O_CLOEXEC") != 3:
    raise SystemExit("managed openat descriptors are not created atomically CLOEXEC")
if pinned_path_source.count("F_DUPFD_CLOEXEC") != 1:
    raise SystemExit("managed root descriptor duplication is not atomically CLOEXEC")
if "setCloseOnExec" in pinned_path_source or "dup(rootFd)" in pinned_path_source:
    raise SystemExit("non-atomic managed descriptor CLOEXEC setup remains")
print("Aria2 pinned helper atomic CLOEXEC source contract: PASS")

print("Aria2 managed metadata accessor routing: PASS")
PY

# Inject one interrupted mkdirat to exercise the retry path in openParent().
cat > "$TMP_DIR/pinned-mkdirat-eintr.cc" <<'CPP'
#include <cerrno>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

static int mkdirat_calls = 0;
static int injectedMkdirat(int dirfd, const char* path, mode_t mode);

#define mkdirat injectedMkdirat
#include "PinnedPath.h"
#undef mkdirat

static int injectedMkdirat(int dirfd, const char* path, mode_t mode)
{
    ++mkdirat_calls;
    if (mkdirat_calls == 1) {
        errno = EINTR;
        return -1;
    }
    return ::mkdirat(dirfd, path, mode);
}

int main(int argc, char** argv)
{
    if (argc != 3) return 2;
    int root = open(argv[2], O_RDONLY | O_DIRECTORY);
    if (root < 0) return 3;
    if (dup2(root, 7) < 0) return 4;
    if (root != 7) close(root);

    int fd = aria2::pinnedpath::openFile(
        argv[1], O_CREAT | O_WRONLY, 0600, true);
    if (fd < 0) return 5;
    if (mkdirat_calls != 2) {
        close(fd);
        return 6;
    }

    struct stat st;
    if (fstat(fd, &st) < 0 || !S_ISREG(st.st_mode) ||
        st.st_nlink != 1 || st.st_size != 0) {
        close(fd);
        return 7;
    }
    if (write(fd, "ok", 2) != 2) {
        close(fd);
        return 8;
    }
    if (fstat(fd, &st) < 0 || st.st_size != 2) {
        close(fd);
        return 9;
    }
    return close(fd) == 0 ? 0 : 10;
}
CPP
g++ -std=c++11 -I "$ARIA2_SOURCE_DIR" \
    "$TMP_DIR/pinned-mkdirat-eintr.cc" -o "$TMP_DIR/pinned-mkdirat-eintr" ||
    fail "could not build the mkdirat EINTR regression probe"
if ! "$TMP_DIR/pinned-mkdirat-eintr" \
    "$PINNED_CONFIG"mkdirat-eintr/created.bin "$TMP_DIR/config"; then
    fail "managed parent creation did not retry mkdirat after EINTR"
fi
printf '%s\n' 'Aria2 pinned mkdirat EINTR retry: PASS'

printf '%s\n' 'outside metadata sentinel' > "$TMP_DIR/metadata-sentinel"
printf '%s' 'metadata regular file' > "$TMP_DIR/config/metadata-regular"
ln "$TMP_DIR/metadata-sentinel" "$TMP_DIR/config/metadata-hardlink"
ln -s "$TMP_DIR/metadata-sentinel" "$TMP_DIR/config/metadata-link"
ln -s "$TMP_DIR/no-such-metadata-target" "$TMP_DIR/config/metadata-dangling"
mkdir -p "$TMP_DIR/metadata-external"
printf '%s\n' 'outside parent metadata' > "$TMP_DIR/metadata-external/secret"
ln -s "$TMP_DIR/metadata-external" "$TMP_DIR/config/metadata-parent-link"
ln -s "$TMP_DIR/metadata-sentinel" "$TMP_DIR/output/metadata-link"
ln -s "$TMP_DIR/metadata-external" "$TMP_DIR/output/metadata-parent-link"
ln "$TMP_DIR/metadata-sentinel" "$TMP_DIR/output/metadata-hardlink"
cat > "$TMP_DIR/pinned-stat.cc" <<'CPP'
#include "PinnedPath.h"
#include <cerrno>
#include <cstring>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

int main(int argc, char** argv)
{
    if (argc != 12) return 2;
    int root = open(argv[7], O_RDONLY | O_DIRECTORY);
    if (root < 0) return 3;
    if (dup2(root, 7) < 0) return 4;
    if (root != 7) close(root);
    int downloadRoot = open(argv[11], O_RDONLY | O_DIRECTORY);
    if (downloadRoot < 0) return 14;
    if (dup2(downloadRoot, 9) < 0) return 15;
    if (downloadRoot != 9) close(downloadRoot);

    struct stat linkStat, targetStat, danglingStat, regularStat, hardlinkStat, parentStat;
    struct stat downloadLinkStat, downloadParentStat, downloadHardlinkStat;
    struct stat configRootStat, configPathStat, downloadRootStat, downloadPathStat;
    if (fstat(7, &configRootStat) < 0 ||
        aria2::pinnedpath::statFile("/proc/self/fd/7/.", &configPathStat) < 0 ||
        !S_ISDIR(configPathStat.st_mode) ||
        configRootStat.st_dev != configPathStat.st_dev ||
        configRootStat.st_ino != configPathStat.st_ino)
        return 21;
    if (fstat(9, &downloadRootStat) < 0 ||
        aria2::pinnedpath::statFile("/proc/self/fd/9/.", &downloadPathStat) < 0 ||
        !S_ISDIR(downloadPathStat.st_mode) ||
        downloadRootStat.st_dev != downloadPathStat.st_dev ||
        downloadRootStat.st_ino != downloadPathStat.st_ino)
        return 22;

    int rootParentFd = -1;
    std::string rootLeaf;
    errno = 0;
    if (aria2::pinnedpath::openParent("/proc/self/fd/7/.", false,
                                      rootParentFd, rootLeaf) == 0) {
        close(rootParentFd);
        return 23;
    }
    if (errno != EISDIR) return 24;

    errno = 0;
    if (aria2::pinnedpath::openParent("/proc/self/fd/9/.", false,
                                      rootParentFd, rootLeaf) == 0) {
        close(rootParentFd);
        return 25;
    }
    if (errno != EISDIR) return 26;

    if (aria2::pinnedpath::statFile(argv[1], &linkStat) < 0 ||
        !S_ISLNK(linkStat.st_mode)) return 5;
    if (stat(argv[2], &targetStat) < 0 || !S_ISREG(targetStat.st_mode))
        return 6;
    if (linkStat.st_ino == targetStat.st_ino ||
        linkStat.st_size != static_cast<off_t>(std::strlen(argv[2])))
        return 7;

    if (aria2::pinnedpath::statFile(argv[3], &danglingStat) < 0 ||
        !S_ISLNK(danglingStat.st_mode)) return 8;
    if (aria2::pinnedpath::statFile(argv[4], &regularStat) < 0 ||
        !S_ISREG(regularStat.st_mode) || regularStat.st_size != 21)
        return 9;

    errno = 0;
    if (aria2::pinnedpath::statFile(argv[6], &hardlinkStat) == 0)
        return 10;
    if (errno != EPERM) return 11;

    errno = 0;
    if (aria2::pinnedpath::statFile(argv[5], &parentStat) == 0)
        return 12;
    if (errno != ELOOP && errno != ENOTDIR) return 13;

    if (aria2::pinnedpath::statFile(argv[8], &downloadLinkStat) < 0 ||
        !S_ISLNK(downloadLinkStat.st_mode) ||
        downloadLinkStat.st_size != static_cast<off_t>(std::strlen(argv[2])))
        return 16;
    errno = 0;
    if (aria2::pinnedpath::statFile(argv[9], &downloadParentStat) == 0)
        return 17;
    if (errno != ELOOP && errno != ENOTDIR) return 18;
    errno = 0;
    if (aria2::pinnedpath::statFile(argv[10], &downloadHardlinkStat) == 0)
        return 19;
    if (errno != EPERM) return 20;
    return 0;
}
CPP
g++ -std=c++11 -I "$ARIA2_SOURCE_DIR" \
    "$TMP_DIR/pinned-stat.cc" -o "$TMP_DIR/pinned-stat" ||
    fail "could not build the pinned metadata regression probe"
if "$TMP_DIR/pinned-stat" \
    "$PINNED_CONFIG"metadata-link "$TMP_DIR/metadata-sentinel" \
    "$PINNED_CONFIG"metadata-dangling \
    "$PINNED_CONFIG"metadata-regular \
    "$PINNED_CONFIG"metadata-parent-link/secret \
    "$PINNED_CONFIG"metadata-hardlink "$TMP_DIR/config" \
    "$PINNED_DIR"/metadata-link \
    "$PINNED_DIR"/metadata-parent-link/secret \
    "$PINNED_DIR"/metadata-hardlink "$TMP_DIR/output"; then
    :
else
    metadata_status=$?
    fail "fd7/fd9 managed metadata probe failed (exit $metadata_status): symlink/hardlink confinement regression"
fi
[ "$(cat "$TMP_DIR/metadata-sentinel")" = "outside metadata sentinel" ] ||
    fail "managed metadata probe modified its external hardlink sentinel"
[ -L "$TMP_DIR/config/metadata-link" ] &&
    [ -L "$TMP_DIR/config/metadata-dangling" ] &&
    [ -L "$TMP_DIR/config/metadata-parent-link" ] &&
    [ -L "$TMP_DIR/output/metadata-link" ] &&
    [ -L "$TMP_DIR/output/metadata-parent-link" ] ||
    fail "managed metadata probe changed a symlink leaf or parent"

printf '%s\n' 'outside hardlink sentinel' > "$TMP_DIR/hardlink-sentinel"
ln "$TMP_DIR/hardlink-sentinel" "$TMP_DIR/config/hardlink-target"
printf '%s\n' 'regular hardlink-probe target' > "$TMP_DIR/config/hardlink-regular"
cat > "$TMP_DIR/pinned-hardlink.cc" <<'CPP'
#include "PinnedPath.h"
#include <cerrno>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

int main(int argc, char** argv)
{
    if (argc != 4) return 2;
    struct stat before, after, regular;
    if (stat(argv[2], &before) < 0) return 3;

    errno = 0;
    int fd = aria2::pinnedpath::openFile(
        argv[1], O_WRONLY | O_TRUNC, 0600, false);
    if (fd >= 0) {
        close(fd);
        return 4;
    }
    if (errno != EPERM) return 5;

    errno = 0;
    int readFd = aria2::pinnedpath::openFile(
        argv[1], O_RDONLY, 0600, false);
    if (readFd >= 0) {
        close(readFd);
        return 12;
    }
    if (errno != EPERM) return 13;

    errno = 0;
    if (aria2::pinnedpath::utimePath(argv[1], 1, 1) == 0 ||
        errno != EPERM) return 6;
    if (stat(argv[2], &after) < 0 ||
        before.st_mtime != after.st_mtime ||
        before.st_size != after.st_size) return 7;

    fd = aria2::pinnedpath::openFile(
        argv[3], O_WRONLY | O_TRUNC, 0600, false);
    if (fd < 0) return 8;
    const int descriptorFlags = fcntl(fd, F_GETFD);
    if (descriptorFlags < 0 || (descriptorFlags & FD_CLOEXEC) == 0) {
        close(fd);
        return 14;
    }
    close(fd);

    int parentFd = -1;
    std::string leaf;
    if (aria2::pinnedpath::openParent(argv[3], false, parentFd, leaf) != 0)
        return 15;
    const int parentFlags = fcntl(parentFd, F_GETFD);
    if (parentFlags < 0 || (parentFlags & FD_CLOEXEC) == 0) {
        close(parentFd);
        return 16;
    }
    close(parentFd);

    fd = aria2::pinnedpath::openFile(
        argv[3], O_WRONLY | O_TRUNC, 0600, false);
    if (fd < 0) return 17;
    if (write(fd, "ok", 2) != 2) {
        close(fd);
        return 9;
    }
    if (close(fd) < 0) return 10;
    if (stat(argv[3], &regular) < 0 || regular.st_size != 2) return 11;
    return 0;
}
CPP
g++ -std=c++11 -I "$ARIA2_SOURCE_DIR" \
    "$TMP_DIR/pinned-hardlink.cc" -o "$TMP_DIR/pinned-hardlink" || \
    fail "could not build the pinned hardlink regression probe"
if ! "$TMP_DIR/pinned-hardlink" \
    "$PINNED_CONFIG"hardlink-target "$TMP_DIR/hardlink-sentinel" \
    "$PINNED_CONFIG"hardlink-regular; then
    fail "managed descriptor reads, writes or utime accepted a multiply-linked file"
fi
[ "$(cat "$TMP_DIR/hardlink-sentinel")" = "outside hardlink sentinel" ] ||
    fail "managed hardlink operation modified its external sentinel"
[ "$(cat "$TMP_DIR/config/hardlink-regular")" = "ok" ] ||
    fail "managed single-link regular-file write regressed"
[ -f "$TMP_DIR/config/hardlink-target" ] ||
    fail "managed hardlink rejection removed its link entry"

# Torrent and Metalink file parsers use direct open(2), not BufferedFile.
# Verify their managed inputs use fd7 too, for both regular files and symlinks.
printf '%s' 'd8:announce20:http://127.0.0.1:1/a4:infod6:lengthi0e4:name8:safe.bin12:piece lengthi16384e6:pieces0:ee' \
    > "$TMP_DIR/config/managed.torrent"
"$ARIA2C" --conf-path="$TMP_DIR/aria2.conf" --dir="$PINNED_DIR" \
    --show-files=true "$PINNED_CONFIG"managed.torrent \
    >"$TMP_DIR/managed-torrent.log" 2>&1 || {
    cat "$TMP_DIR/managed-torrent.log" >&2
    fail "Aria2 could not parse a regular torrent beneath pinned fd 7"
}
grep -F "safe.bin" "$TMP_DIR/managed-torrent.log" >/dev/null ||
    fail "managed torrent parser did not list its regular input file"

printf '%s' 'd8:announce20:http://127.0.0.1:1/a4:infod6:lengthi0e4:name11:outside.bin12:piece lengthi16384e6:pieces0:ee' \
    > "$TMP_DIR/outside.torrent"
ln -s "$TMP_DIR/outside.torrent" "$TMP_DIR/config/torrent-link.torrent"
"$ARIA2C" --conf-path="$TMP_DIR/aria2.conf" --dir="$PINNED_DIR" \
    --show-files=true "$PINNED_CONFIG"torrent-link.torrent \
    >"$TMP_DIR/torrent-link.log" 2>&1 || true
if grep -F "outside.bin" "$TMP_DIR/torrent-link.log" >/dev/null; then
    cat "$TMP_DIR/torrent-link.log" >&2
    fail "torrent parser followed a symlink out of the pinned config root"
fi
[ -L "$TMP_DIR/config/torrent-link.torrent" ] ||
    fail "torrent parser replaced its rejected symlink"

cat > "$TMP_DIR/config/managed.meta4" <<'EOF'
<?xml version="1.0" encoding="UTF-8"?>
<metalink xmlns="urn:ietf:params:xml:ns:metalink">
  <file name="safe-meta.bin">
    <url>http://127.0.0.1:1/not-requested</url>
  </file>
</metalink>
EOF
"$ARIA2C" --conf-path="$TMP_DIR/aria2.conf" --dir="$PINNED_DIR" \
    --show-files=true "$PINNED_CONFIG"managed.meta4 \
    >"$TMP_DIR/managed-metalink.log" 2>&1 || {
    cat "$TMP_DIR/managed-metalink.log" >&2
    fail "Aria2 could not parse a regular Metalink beneath pinned fd 7"
}
grep -F "safe-meta.bin" "$TMP_DIR/managed-metalink.log" >/dev/null ||
    fail "managed Metalink parser did not list its regular input file"

cat > "$TMP_DIR/outside.meta4" <<'EOF'
<?xml version="1.0" encoding="UTF-8"?>
<metalink xmlns="urn:ietf:params:xml:ns:metalink">
  <file name="outside-meta.bin">
    <url>http://127.0.0.1:1/not-requested</url>
  </file>
</metalink>
EOF
ln -s "$TMP_DIR/outside.meta4" "$TMP_DIR/config/metalink-link.meta4"
"$ARIA2C" --conf-path="$TMP_DIR/aria2.conf" --dir="$PINNED_DIR" \
    --show-files=true "$PINNED_CONFIG"metalink-link.meta4 \
    >"$TMP_DIR/metalink-link.log" 2>&1 || true
if grep -F "outside-meta.bin" "$TMP_DIR/metalink-link.log" >/dev/null; then
    cat "$TMP_DIR/metalink-link.log" >&2
    fail "Metalink parser followed a symlink out of the pinned config root"
fi
[ -L "$TMP_DIR/config/metalink-link.meta4" ] ||
    fail "Metalink parser replaced its rejected symlink"

PORT=$(cat "$TMP_DIR/server.port")
case "$PORT" in ''|*[!0-9]*) fail "local HTTP fixture returned an invalid port" ;; esac
SOURCE_URI="http://127.0.0.1:$PORT/source.bin"
SESSION_URI="http://127.0.0.1:$PORT/session-large.bin"
MAGNET_URI='magnet:?xt=urn:btih:0123456789abcdef0123456789abcdef01234567&dn=aria2-dht-confinement-test'

# The CLI --dir must override the config-file directory and retain valid
# nested relative output names under the pinned service download root.
if ! "$ARIA2C" --conf-path="$TMP_DIR/aria2.conf" --dir="$PINNED_DIR" \
    --out=nested/result.bin --allow-overwrite=true \
    "$SOURCE_URI" >"$TMP_DIR/safe.log" 2>&1; then
    cat "$TMP_DIR/safe.log" >&2
    fail "aria2 rejected a safe nested --out path"
fi
cmp "$TMP_DIR/source.bin" "$TMP_DIR/output/nested/result.bin" ||
    fail "safe nested --out did not write beneath the CLI --dir"
# Progress sidecars also use temp+rename. A pre-planted temp symlink must
# not redirect Aria2's metadata write outside the pinned download root.
printf '%s\n' 'outside progress sentinel' > "$TMP_DIR/progress-sentinel"
ln -s "$TMP_DIR/progress-sentinel" "$TMP_DIR/output/nested/progress.bin.aria2__temp"
if ! "$ARIA2C" --conf-path="$TMP_DIR/aria2.conf" --dir="$PINNED_DIR" \
    --out=nested/progress.bin --allow-overwrite=true --force-save=true \
    "$SOURCE_URI" >"$TMP_DIR/progress.log" 2>&1; then
    cat "$TMP_DIR/progress.log" >&2
    fail "aria2 failed the progress-sidecar symlink regression transfer"
fi
[ "$(cat "$TMP_DIR/progress-sentinel")" = "outside progress sentinel" ] ||
    fail "progress-sidecar temp symlink modified its external target"
[ ! -L "$TMP_DIR/output/nested/progress.bin.aria2__temp" ] ||
    fail "progress-sidecar writer left a stale temp symlink"


expect_rejected()
{
    option=$1
    expected=$2
    if "$ARIA2C" --conf-path="$TMP_DIR/aria2.conf" --dir="$PINNED_DIR" \
        "$option" "$SOURCE_URI" >"$TMP_DIR/rejected.log" 2>&1; then
        fail "aria2 accepted unsafe path option: $option"
    fi
    grep -F -- "$expected" "$TMP_DIR/rejected.log" >/dev/null || {
        cat "$TMP_DIR/rejected.log" >&2
        fail "aria2 rejected $option for an unexpected reason"
    }
}

expect_rejected '--out=../escape.bin' \
    'The path for --out must stay inside --dir.'
expect_rejected '--out=/tmp/escape.bin' \
    'The path for --out must stay inside --dir.'
expect_rejected '--index-out=1=../escape.bin' \
    'The path for --index-out must stay inside --dir.'

# A pre-existing output leaf symlink must not redirect overwrite-mode writes.
printf '%s\n' 'outside sentinel' > "$TMP_DIR/sentinel.bin"
ln -s "$TMP_DIR/sentinel.bin" "$TMP_DIR/output/nested/linked.bin"
if "$ARIA2C" --conf-path="$TMP_DIR/aria2.conf" --dir="$PINNED_DIR" \
    --out=nested/linked.bin --allow-overwrite=true \
    "$SOURCE_URI" >"$TMP_DIR/symlink.log" 2>&1; then
    fail "aria2 followed a symlink at the output leaf"
fi
[ "$(cat "$TMP_DIR/sentinel.bin")" = "outside sentinel" ] ||
    fail "output symlink modified its external target"
[ -L "$TMP_DIR/output/nested/linked.bin" ] ||
    fail "aria2 replaced the rejected output symlink"

# A hard link inside the pinned download tree must not let an overwrite
# truncate a second pathname that points at the same inode.
printf '%s\n' 'outside download hardlink sentinel' > "$TMP_DIR/download-hardlink-sentinel"
ln "$TMP_DIR/download-hardlink-sentinel" "$TMP_DIR/output/nested/hardlinked.bin"
if "$ARIA2C" --conf-path="$TMP_DIR/aria2.conf" --dir="$PINNED_DIR" \
    --out=nested/hardlinked.bin --allow-overwrite=true \
    "$SOURCE_URI" >"$TMP_DIR/hardlink-download.log" 2>&1; then
    fail "aria2 overwrote a multiply-linked managed download leaf"
fi
[ "$(cat "$TMP_DIR/download-hardlink-sentinel")" = "outside download hardlink sentinel" ] ||
    fail "download hardlink overwrite modified its external sentinel"
[ -f "$TMP_DIR/output/nested/hardlinked.bin" ] ||
    fail "download hardlink rejection removed its managed link"

# Reject an intermediate symlink pointing outside the pinned Downloads root.
mkdir -p "$TMP_DIR/external"
ln -s "$TMP_DIR/external" "$TMP_DIR/output/nested/escape"
if "$ARIA2C" --conf-path="$TMP_DIR/aria2.conf" --dir="$PINNED_DIR" \
    --out=nested/escape/newdir/escaped.bin --allow-overwrite=true \
    "$SOURCE_URI" >"$TMP_DIR/parent-symlink.log" 2>&1; then
    fail "aria2 followed a symlink in an output parent directory"
fi
[ ! -e "$TMP_DIR/external/newdir" ] ||
    fail "parent-directory symlink created a nested directory outside the pinned root"
[ ! -e "$TMP_DIR/external/escaped.bin" ] ||
    fail "parent-directory symlink redirected output outside the pinned root"
[ -L "$TMP_DIR/output/nested/escape" ] ||
    fail "aria2 replaced the rejected parent-directory symlink"


# SessionSerializer publishes <session-file>__temp before its final rename.
# Keep a transfer active so its periodic save exercises the pinned config root.
printf '%s\n' 'outside session sentinel' > "$TMP_DIR/session-sentinel"
ln -s "$TMP_DIR/session-sentinel" "$TMP_DIR/config/incomplete.lst__temp"
"$ARIA2C" --conf-path="$TMP_DIR/aria2.conf" --dir="$PINNED_DIR" \
    --save-session="$PINNED_CONFIG"'incomplete.lst' --save-session-interval=1 \
    --max-download-limit=1K --console-log-level=error \
    --out=nested/session.bin "$SESSION_URI" >"$TMP_DIR/session.log" 2>&1 &
ARIA2_PID=$!
sleep 3
if ! kill -0 "$ARIA2_PID" 2>/dev/null; then
    cat "$TMP_DIR/session.log" >&2
    fail "Aria2 exited before the session temp-path regression ran"
fi
kill -INT "$ARIA2_PID" >/dev/null 2>&1 || true
if wait "$ARIA2_PID"; then :; else :; fi
ARIA2_PID=
[ -f "$TMP_DIR/config/incomplete.lst" ] ||
    fail "session serializer did not publish the session file"
grep -F "$SESSION_URI" "$TMP_DIR/config/incomplete.lst" >/dev/null ||
    fail "session serializer did not preserve the active download"
[ "$(cat "$TMP_DIR/session-sentinel")" = "outside session sentinel" ] ||
    fail "session temp symlink modified its external target"
[ ! -L "$TMP_DIR/config/incomplete.lst__temp" ] ||
    fail "session serializer left a stale temp symlink"

# A compressed session file uses GZipFile rather than BufferedFile.
# It must retain the same descriptor-relative no-follow guarantees.
printf '%s\n' 'outside gzip session sentinel' > "$TMP_DIR/session-gzip-sentinel"
ln -s "$TMP_DIR/session-gzip-sentinel" "$TMP_DIR/config/incomplete.lst.gz__temp"
"$ARIA2C" --conf-path="$TMP_DIR/aria2.conf" --dir="$PINNED_DIR" \
    --save-session="$PINNED_CONFIG"'incomplete.lst.gz' --save-session-interval=1 \
    --max-download-limit=1K --console-log-level=error \
    --out=nested/session-gzip.bin "$SESSION_URI" >"$TMP_DIR/session-gzip.log" 2>&1 &
ARIA2_PID=$!
sleep 3
if ! kill -0 "$ARIA2_PID" 2>/dev/null; then
    cat "$TMP_DIR/session-gzip.log" >&2
    fail "Aria2 exited before the compressed-session regression ran"
fi
kill -INT "$ARIA2_PID" >/dev/null 2>&1 || true
if wait "$ARIA2_PID"; then :; else :; fi
ARIA2_PID=
[ -f "$TMP_DIR/config/incomplete.lst.gz" ] ||
    fail "compressed session serializer did not publish the session file"
gzip -dc "$TMP_DIR/config/incomplete.lst.gz" > "$TMP_DIR/session-gzip.txt" ||
    fail "compressed session file was not readable"
grep -F "$SESSION_URI" "$TMP_DIR/session-gzip.txt" >/dev/null ||
    fail "compressed session file did not preserve the active download"
[ "$(cat "$TMP_DIR/session-gzip-sentinel")" = "outside gzip session sentinel" ] ||
    fail "compressed-session temp symlink modified its external target"
[ ! -L "$TMP_DIR/config/incomplete.lst.gz__temp" ] ||
    fail "compressed session serializer left a stale temp symlink"

# Old session files can contain per-download dir= entries. They must no
# longer override the service's descriptor-pinned global --dir.
mkdir -p "$TMP_DIR/legacy-external"
cat > "$TMP_DIR/legacy.session" <<EOF
$SOURCE_URI
 dir=$TMP_DIR/legacy-external
 out=legacy-session.bin
EOF
if ! "$ARIA2C" --conf-path="$TMP_DIR/aria2.conf" --dir="$PINNED_DIR" \
    --input-file="$TMP_DIR/legacy.session" --allow-overwrite=true \
    >"$TMP_DIR/legacy-session.log" 2>&1; then
    cat "$TMP_DIR/legacy-session.log" >&2
    fail "aria2 could not resume a legacy session entry"
fi
cmp "$TMP_DIR/source.bin" "$TMP_DIR/output/legacy-session.bin" ||
    fail "legacy session dir= escaped the pinned service directory"
[ ! -e "$TMP_DIR/legacy-external/legacy-session.bin" ] ||
    fail "legacy session dir= wrote outside the pinned service directory"

# Compressed input lists use GZipFile in READ mode. Keep the file beneath
# the config descriptor so it exercises the same pinned openat path.
gzip -c "$TMP_DIR/legacy.session" > "$TMP_DIR/config/legacy.session.gz"
if ! "$ARIA2C" --conf-path="$TMP_DIR/aria2.conf" --dir="$PINNED_DIR" \
    --input-file="$PINNED_CONFIG"legacy.session.gz --allow-overwrite=true \
    >"$TMP_DIR/legacy-gzip.log" 2>&1; then
    cat "$TMP_DIR/legacy-gzip.log" >&2
    fail "aria2 could not read a compressed legacy session from the pinned config root"
fi
cmp "$TMP_DIR/source.bin" "$TMP_DIR/output/legacy-session.bin" ||
    fail "compressed legacy session was not read through the pinned config root"
[ ! -e "$TMP_DIR/legacy-external/legacy-session.bin" ] ||
    fail "compressed legacy session dir= wrote outside the pinned service directory"

# A compressed input-list symlink must not make GZipFile read outside
# the pinned config root, even when its target contains a valid download.
cat > "$TMP_DIR/gzip-symlink.session" <<EOF
$SOURCE_URI
 out=gzip-symlink.bin
EOF
gzip -c "$TMP_DIR/gzip-symlink.session" > "$TMP_DIR/gzip-external.list.gz"
ln -s "$TMP_DIR/gzip-external.list.gz" "$TMP_DIR/config/gzip-symlink.list.gz"
"$ARIA2C" --conf-path="$TMP_DIR/aria2.conf" --dir="$PINNED_DIR" \
    --input-file="$PINNED_CONFIG"gzip-symlink.list.gz --allow-overwrite=true \
    >"$TMP_DIR/gzip-symlink.log" 2>&1 || true
[ ! -e "$TMP_DIR/output/gzip-symlink.bin" ] &&
    [ ! -L "$TMP_DIR/output/gzip-symlink.bin" ] ||
    fail "compressed input-list symlink was followed outside the pinned config root"
[ -L "$TMP_DIR/config/gzip-symlink.list.gz" ] ||
    fail "compressed input-list symlink was replaced"
gzip -t "$TMP_DIR/gzip-external.list.gz" ||
    fail "compressed input-list symlink target was modified"


# DHT is initialized by a BitTorrent request group, not an HTTP transfer.
# Use a metadata-only magnet so shutdown reaches DHTAutoSaveCommand without
# requiring a tracker, peer or successful metadata exchange.
mkdir -p "$TMP_DIR/dht-valid"
exec 7<&-
exec 7<"$TMP_DIR/dht-valid"
PINNED_CONFIG=/proc/self/fd/7/
"$ARIA2C" --conf-path="$TMP_DIR/aria2.conf" --dir="$PINNED_DIR" \
    --enable-dht=true --enable-dht6=false --dht-listen-port=54232 \
    --dht-file-path="$PINNED_CONFIG".cache/aria2/dht.dat \
    --bt-metadata-only=true --console-log-level=info \
    "$MAGNET_URI" >"$TMP_DIR/dht-valid.log" 2>&1 &
ARIA2_PID=$!
sleep 1
if ! kill -0 "$ARIA2_PID" 2>/dev/null; then
    cat "$TMP_DIR/dht-valid.log" >&2
    fail "Aria2 exited before the pinned DHT cache creation regression ran"
fi
kill -INT "$ARIA2_PID" >/dev/null 2>&1 || true
if wait "$ARIA2_PID"; then :; else :; fi
ARIA2_PID=
[ -s "$TMP_DIR/dht-valid/.cache/aria2/dht.dat" ] || {
    cat "$TMP_DIR/dht-valid.log" >&2
    fail "DHT autosave did not create its absent cache parents beneath fd 7"
}
[ ! -e "$TMP_DIR/dht-valid/.cache/aria2/dht.dat__temp" ] ||
    fail "DHT autosave left its temporary file after successful publication"

# Non-pinned DHT paths retain the regular user-facing behavior: create
# missing parent directories instead of silently losing the DHT cache.
exec 7<&-
exec 7<"$TMP_DIR/config"
PINNED_CONFIG=/proc/self/fd/7/
"$ARIA2C" --conf-path="$TMP_DIR/aria2.conf" --dir="$PINNED_DIR" \
    --enable-dht=true --enable-dht6=false --dht-listen-port=54233 \
    --dht-file-path="$TMP_DIR/dht-unmanaged/nested/dht.dat" \
    --bt-metadata-only=true --console-log-level=info \
    "$MAGNET_URI" >"$TMP_DIR/dht-unmanaged.log" 2>&1 &
ARIA2_PID=$!
sleep 1
if ! kill -0 "$ARIA2_PID" 2>/dev/null; then
    cat "$TMP_DIR/dht-unmanaged.log" >&2
    fail "Aria2 exited before the unmanaged DHT directory compatibility test"
fi
kill -INT "$ARIA2_PID" >/dev/null 2>&1 || true
if wait "$ARIA2_PID"; then :; else :; fi
ARIA2_PID=
[ -s "$TMP_DIR/dht-unmanaged/nested/dht.dat" ] || {
    cat "$TMP_DIR/dht-unmanaged.log" >&2
    fail "unmanaged DHT path did not create its missing parent directories"
}

# DHT autosave previously mkdirs() its cache path through pathname resolution.
# A symlinked cache parent must not create directories outside the pinned fd 7.
mkdir -p "$TMP_DIR/dht-config" "$TMP_DIR/dht-external"
ln -s "$TMP_DIR/dht-external" "$TMP_DIR/dht-config/.cache"
exec 7<&-
exec 7<"$TMP_DIR/dht-config"
PINNED_CONFIG=/proc/self/fd/7/
"$ARIA2C" --conf-path="$TMP_DIR/aria2.conf" --dir="$PINNED_DIR" \
    --enable-dht=true --enable-dht6=false --dht-listen-port=54231 \
    --dht-file-path="$PINNED_CONFIG".cache/aria2/dht.dat \
    --bt-metadata-only=true --console-log-level=info \
    "$MAGNET_URI" >"$TMP_DIR/dht.log" 2>&1 &
ARIA2_PID=$!
sleep 1
if ! kill -0 "$ARIA2_PID" 2>/dev/null; then
    cat "$TMP_DIR/dht.log" >&2
    fail "Aria2 exited before its DHT shutdown save"
fi
kill -INT "$ARIA2_PID" >/dev/null 2>&1 || true
if wait "$ARIA2_PID"; then :; else :; fi
ARIA2_PID=
grep -F "Failed to save DHT routing table" "$TMP_DIR/dht.log" >/dev/null || {
    cat "$TMP_DIR/dht.log" >&2
    fail "DHT autosave did not exercise the pinned-cache symlink path"
}
[ -L "$TMP_DIR/dht-config/.cache" ] ||
    fail "DHT autosave replaced its rejected cache symlink"
[ ! -e "$TMP_DIR/dht-external/aria2" ] ||
    fail "DHT autosave created directories through the cache symlink"

echo "Aria2 download, torrent/Metalink input confinement, hardlink/symlink rejection, progress/session metadata, gzip input, DHT and unmanaged-cache compatibility: PASS"
