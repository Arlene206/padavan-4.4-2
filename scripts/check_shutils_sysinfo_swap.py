from pathlib import Path

source = Path("trunk/user/shared/src/shutils.c").read_text()
policy = Path("trunk/user/shared/src/sysinfo_swap_policy.h").read_text()
test = Path("trunk/user/shared/src/tests/sysinfo_swap_policy.c").read_text()

start = source.index("get_swap_size(void)")
opening = source.index("{", start)
depth = 0
for position in range(opening, len(source)):
    if source[position] == "{":
        depth += 1
    elif source[position] == "}":
        depth -= 1
        if depth == 0:
            body = source[opening + 1:position]
            break
else:
    raise AssertionError("unterminated get_swap_size()")

assert "return shutils_sysinfo_swap_size(sysinfo);" in body
assert "get_info == NULL || get_info(&info) != 0" in policy
assert policy.index("get_info(&info) != 0") < policy.index("info.totalswap")
for marker in ("fake_sysinfo_failure", "fake_sysinfo_with_swap",
               "fake_sysinfo_without_swap", "shutils_sysinfo_swap_size(NULL)"):
    assert marker in test, "missing sysinfo swap test: " + marker
print("get_swap_size checked sysinfo integration contract: PASS")
