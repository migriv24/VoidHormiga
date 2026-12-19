"""lint_tests_registered.py — every test source is a test the build runs.

A test file that CMakeLists.txt never names is never compiled, so it can be
broken and look written. tests/pagina_smoke.cpp shipped in 0.6.0 that way: it
did not compile (a `\\n` an edit made into a real newline), and nothing ran it
(okf/discussion/2026-12-18-the-test-nothing-ran.md). This fails when a
`tests/*.cpp` is not named in CMakeLists.txt.

    python tools/lint_tests_registered.py          # non-zero when one is missing
"""
import pathlib
import sys

root = pathlib.Path(__file__).resolve().parent.parent
cmake = (root / "CMakeLists.txt").read_text(encoding="utf-8")
missing = [p.relative_to(root).as_posix() for p in sorted((root / "tests").glob("*.cpp"))
           if p.relative_to(root).as_posix() not in cmake]
for m in missing:
    print(f"lint_tests_registered: {m} is not named in CMakeLists.txt, so nothing builds or runs it")
print(f"lint_tests_registered: {len(missing)} unregistered test source(s)")
sys.exit(1 if missing else 0)
