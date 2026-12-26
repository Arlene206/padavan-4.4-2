#!/usr/bin/env python3
"""Keep storage lifecycle helpers visible in every supported daemon build."""

from pathlib import Path
import re

SOURCE_PATH = Path(__file__).resolve().parents[2] / "trunk/user/rc/src/services_stor.c"
SOURCE = SOURCE_PATH.read_text()
COMMON_GUARD = (
    "defined (APP_MINIDLNA) || defined (APP_FIREFLY) || "
    "defined (APP_TRMD) || defined (APP_ARIA)"
)


def active_if_stack(target_line: int) -> tuple[str, ...]:
    stack: list[str] = []
    directive = re.compile(r"^\s*#\s*(if|ifdef|ifndef|elif|else|endif)\b(.*)$")
    for line_number, line in enumerate(SOURCE.splitlines(), 1):
        if line_number == target_line:
            return tuple(stack)
        match = directive.match(line)
        if not match:
            continue
        kind, expression = match.group(1), match.group(2).strip()
        if kind in ("if", "ifdef", "ifndef"):
            stack.append(expression)
        elif kind in ("elif", "else"):
            if stack:
                stack[-1] = f"{kind} {expression}".strip()
        elif kind == "endif":
            assert stack, f"unmatched #endif at line {line_number}"
            stack.pop()
    raise AssertionError(f"definition line {target_line} is outside the source")


def verify_shared_definition(symbol: str) -> None:
    pattern = re.compile(rf"(?m)^static int\s*\n{re.escape(symbol)}\s*\(")
    definitions = list(pattern.finditer(SOURCE))
    assert len(definitions) == 1, (
        f"{symbol} must have exactly one static definition, found {len(definitions)}"
    )
    definition = definitions[0]
    line_number = SOURCE.count("\n", 0, definition.start()) + 1
    guards = active_if_stack(line_number)
    assert guards == (COMMON_GUARD,), (
        f"{symbol} must be compiled under the shared daemon guard, got {guards!r}"
    )

    occurrences = list(re.finditer(rf"\b{re.escape(symbol)}\s*\(", SOURCE))
    identifier_position = definition.start() + definition.group(0).rfind(symbol)
    assert occurrences and occurrences[0].start() == identifier_position, (
        f"{symbol} must be defined before every app-specific call site"
    )


def main() -> None:
    for helper in ("storage_media_link_publish", "storage_rollback_failed_start"):
        verify_shared_definition(helper)
    print("Storage daemon shared-helper preprocessor scope regression: PASS")


if __name__ == "__main__":
    main()
