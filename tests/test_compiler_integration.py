#!/usr/bin/env python3
# test_compiler_integration.py
# IFJ_IAL_compiler, 19.11. 2026
# Authors: Dominik Pazdera (xpazded00)
# Standard: Python 3
# End-to-end tests: compile IFJ26 sources and run the output in ic26int.
"""Run the compiler and official IFJcode26 interpreter end to end."""

import argparse
from dataclasses import dataclass
from pathlib import Path
import subprocess
import tempfile


ROOT = Path(__file__).resolve().parent.parent
MAIN = b"import ifj26.*\n@main def run(): Unit =\n"
EXAMPLES = ("basic/factorial", "basic/strings", "extensions/funexp")


@dataclass(frozen=True)
class Case:
    name: str
    source: bytes
    stdin: bytes = b""
    stdout: bytes = b""
    compiler_exit: int = 0
    interpreter_exit: int = 0


def load_example(root: Path, name: str) -> Case:
    example = root / name
    return Case(
        name,
        example.with_suffix(".scala").read_bytes(),
        example.with_suffix(".in").read_bytes(),
        example.with_suffix(".out").read_bytes(),
    )


def run_case(case: Case, compiler: Path, interpreter: Path, target: Path) -> None:
    compiled = subprocess.run(
        [compiler], input=case.source, capture_output=True, timeout=5
    )
    if compiled.returncode != case.compiler_exit:
        raise AssertionError(
            f"compiler exit {compiled.returncode}, expected {case.compiler_exit}\n"
            f"{compiled.stderr.decode(errors='replace').rstrip()}"
        )
    if case.compiler_exit:
        if compiled.stdout or not compiled.stderr:
            raise AssertionError("expected a diagnostic on stderr and empty stdout")
        return

    if not compiled.stdout.startswith(b".IFJcode26\n"):
        raise AssertionError("missing .IFJcode26 header on stdout")
    target.write_bytes(compiled.stdout)
    executed = subprocess.run(
        [interpreter, target], input=case.stdin, capture_output=True, timeout=5
    )
    if executed.returncode != case.interpreter_exit:
        raise AssertionError(
            f"interpreter exit {executed.returncode}, expected {case.interpreter_exit}\n"
            f"{executed.stderr.decode(errors='replace').rstrip()}"
        )
    if executed.stdout != case.stdout:
        raise AssertionError(f"expected stdout {case.stdout!r}, got {executed.stdout!r}")


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--compiler", type=Path, default=ROOT / "bin/ifj26")
    parser.add_argument(
        "--interpreter", type=Path, default=ROOT / "ic26int-linux-x86_64"
    )
    parser.add_argument("--examples", type=Path, default=ROOT / "tests/examples")
    args = parser.parse_args()
    compiler = args.compiler.resolve()
    interpreter = args.interpreter.resolve()
    for executable in (compiler, interpreter):
        if not executable.is_file():
            parser.error(f"executable not found: {executable}")
    try:
        cases = [load_example(args.examples, name) for name in EXAMPLES]
    except OSError as error:
        parser.error(str(error))

    cases.extend(
        [
            Case(
                "toInt with Int",
                MAIN + b"  val n = toInt(42)\n  print(n)\n",
                stdout=b"42",
            ),
            Case(
                "subStr out of range",
                MAIN + b'  subStr("abc", 3, 3)\n',
                interpreter_exit=40,
            ),
            Case("lexical error", MAIN + b"  $\n", compiler_exit=1),
            Case("missing type", MAIN + b"  val x: = 1\n", compiler_exit=2),
            Case("undefined function", MAIN + b"  missing()\n", compiler_exit=3),
            Case(
                "prolog underscore wildcard is syntax error (#32)",
                b"import ifj26._\n\n@main def main(): Unit =\n  print(1)\n",
                compiler_exit=2,
            ),
            Case(
                "lone underscore variable name is syntax error (#81)",
                MAIN + b"  val _ = 5\n  print(1)\n",
                compiler_exit=2,
            ),
        ]
    )

    failures = 0
    with tempfile.TemporaryDirectory() as directory:
        target = Path(directory) / "program.ifjcode"
        for case in cases:
            try:
                run_case(case, compiler, interpreter, target)
            except (AssertionError, OSError, subprocess.TimeoutExpired) as error:
                failures += 1
                print(f"FAIL {case.name}: {error}")
            else:
                print(f"PASS {case.name}")

    print(f"{len(cases) - failures}/{len(cases)} integration cases passed")
    return int(failures != 0)


if __name__ == "__main__":
    raise SystemExit(main())
