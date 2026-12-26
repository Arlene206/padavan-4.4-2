/*
 * Link-only ABI smoke test for the shipped mipsel/uClibc toolchain.
 *
 * Referencing every descriptor-rooted helper forces the target compiler and
 * libc linker to resolve openat/fstatat/renameat/unlinkat and, importantly,
 * futimens. This binary is intentionally not executed on the host runner.
 */
#include "PinnedPath.h"

int main()
{
  const std::string path = "/proc/self/fd/7/pinnedpath-cross-smoke";
  const std::string renamed = path + ".renamed";
  struct stat metadata;

  (void)aria2::pinnedpath::statFile(path, &metadata);

  const int fd =
      aria2::pinnedpath::openFile(path, O_RDONLY, 0600, false);
  if (fd >= 0) {
    close(fd);
  }

  (void)aria2::pinnedpath::utimePath(path, 1, 1);
  (void)aria2::pinnedpath::renamePath(path, renamed);
  (void)aria2::pinnedpath::removePath(renamed);
  return 0;
}
