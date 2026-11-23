# Deeper compiler and generator tests

Run from the repository root:

```bash
make test-codegen-deep
```

Requirements: Python 3, Make, GCC, a running Docker daemon, and the existing
`ifj26-interpreter` image. The image runs the official interpreter from the
repository. Tests generate fresh IFJcode using `./ifj26`; pre-generated reference
code is not substituted for compiler output.

Select cases or change the timeout:

```bash
python3 tests/codegen_deep/run.py --case 'read_ints_*'
python3 tests/codegen_deep/run.py --case mutual_recursion --timeout 60
```

## Assertions

`cases.json` contains 52 cases using 22 source programs. Every source must compile
successfully. Each case checks the interpreter's exact exit status and exact
stdout bytes, including LF, CR, and NUL. Expected stdout and runtime errors are
specified independently in the manifest, rather than inferred from generated
code. Nonzero runtime statuses 40 and 58 are intentional in selected cases.

The runner continues after individual failures and exits nonzero if any case
fails. Build/Docker setup failures exit with status 2. Compiler and interpreter
processes have separate time limits (default 30 seconds each). A timed-out test
container is removed by its unique name.

Logs are retained under `build/codegen-deep.*`. Each case has its source, input,
generated code, expected and actual stdout, and compiler/interpreter stderr.
The run directory also contains `results.json`; differing outputs have an
`output.diff` file. A failed compilation does not run the interpreter.

## Coverage

- Forward calls and mutual recursion with depth 100/101.
- Binary recursion with two recursive results live at once; local and caller
  variables surviving recursive calls; recursion depth 100.
- Five parameters of different types, argument order, no-argument functions,
  implicit parameter and return conversions, explicit and implicit returns.
- Nested loops, shadowing, fresh loop-local initializers, early return from
  nested loops, dead statements and inactive branches with runtime errors.
- Unit values, equality, discarded return values, and print used as a value.
- 2,000 loop iterations with repeated calls, discarded results, string operations,
  and total 2,005,000 computed independently from an arithmetic sum.
- Recursive string reversal, all ASCII codes 0..127 (checksum 8128), actual NUL
  bytes, escapes, concatenation and substring bounds.
- Numeric and string comparisons, numeric promotions and negative division.
- Double conversion, rounding 1.125 to 1.12, and the sign of negative zero.
- EOF, CRLF, blank lines, unterminated last lines, whitespace, invalid numbers,
  numeric input notations and Int range boundaries.
- Euclid's algorithm with known independent GCD results.

Expected input semantics follow specification sections 1.3 and 4 and the supplied
Scala companion `tests/official/ifj26.scala`. In particular, malformed numeric
input/EOF returns zero, and Int is signed 32-bit. The two Int-boundary cases also
probe overflow: section 1.1 says underflow/overflow is not tested officially, so
these are stricter robustness checks, not a prediction of official scoring.
Float formatting follows the companion and the interpreter conversion
instructions (two decimal places for finite Double values).

## Initial findings, 23 November 2026

The first 51 cases were run in `build/codegen-deep.uk5om_jh`; the additional
block-body Unit case was run in `build/codegen-deep.iy04xotj`.
Combined result: **40 passed, 12 failed**. No compiler production files were
changed as part of adding this suite. Failed expectations remain unchanged.

| Cases | Observed problem |
| --- | --- |
| `unit_and_discard` | Parser rejects the valid inline body `def makeUnit(): Unit = ()` with exit 2. The otherwise identical block-body case passes. |
| `float_formatting` | Unary minus loses negative zero: `0.00,0x0p+0` instead of `-0.00,-0x0p+0`. |
| `read_ints_whitespace`, `read_ints_invalid`, `read_ints_eof`, `read_ints_crlf` | Raw READ failure value `nil` escapes into an Int variable and is printed instead of zero. |
| `read_ints_bounds`, `read_ints_overflow` | Values outside signed 32-bit range are accepted; very large input also exposes `nil`. These include the stricter overflow checks described above. |
| `read_doubles_invalid`, `read_doubles_whitespace`, `read_doubles_eof` | Failed READ reaches FLOAT2STRS as `nil`, causing interpreter error 53 rather than returning zero. |
| `substring_empty_eof` | EOF supplies `nil` to the numeric indices; interpretation fails with 53 rather than the required substring error 40. |

Passing cases show these specific examples work, not full language compliance.
Compiler failures are reported separately from interpreter/output failures so
parser and semantic issues are visible as well as generator issues.
