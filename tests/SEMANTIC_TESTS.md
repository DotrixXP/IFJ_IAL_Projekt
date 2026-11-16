# Semantic analysis tests

`test_semantic_analysis.c` tests the currently implemented semantic analysis
through its public `semantic_analyze()` entry point. It supplements the existing
function-registration tests in `test_semantic.c`.

The new file contains 34 tests, including data-driven cases covering:

- Base literal types and values, parameter and identifier resolution.
- Declaration type inference, explicit types, widening from Int to Double,
  duplicate declarations, shadowing, and scope visibility.
- Unary operators and the full 4-by-4 base-type matrix for each of the ten
  supported binary operators, including string concatenation and comparisons.
- Assignment type compatibility, immutable variables and parameters, and
  undefined targets.
- Boolean conditions, branch isolation, loop scope, and nested expression types.
- Builtin and user function calls, forward references (existing regression),
  argument counts, Any parameters, type compatibility and result types.
- Explicit return types, bare returns, Unit value discard, nested return context,
  invalid return values, and semantic checks after an earlier return.
- Allocation, symbol insertion, diagnostic formatting and internal-error
  propagation. Deliberately malformed AST tests are labelled separately from
  source-language scenarios.

Errors execute in child processes. Tests check exit codes and diagnostics;
successful scenarios also check AST annotations, preserved operand types and
balanced scopes. A one-shot arena allocation failure hook is linked only into
test executables, alongside the existing allocation/formatting/stack hooks.

## Running

```sh
make test
python3 tests/coverage.py --source semantic.c
```

`--source` only selects which production files are reported and checked. All
tests still execute, production code is instrumented at `-O0`, and the threshold
remains 100%. No coverage exclusions or weakened thresholds are used.

## Measured result (64-bit GCC)

- Full suite: **467/467 tests pass**.
- `src/semantic.c`: **273/274 lines (99.64%)**.
- Branch outcomes: **210/211 (99.53%)**.
- All reachable source lines and branch outcomes are covered in this build.

The strict coverage command intentionally returns status 1 because its raw line
coverage is below 100%. The remaining items are:

1. The `return false;` immediately after `error_handler()` in the duplicate
   function-registration branch (currently line 173). `error_handler()` always
   calls `exit()`, so execution cannot reach that return. Replacing the fatal
   error handler with a returning fake would change its contract and would not
   demonstrate coverage of the real compiler. The test task leaves production
   source unchanged.
2. The size-overflow branch of
   `par_count > UINT32_MAX || par_count > SIZE_MAX / sizeof(DataType)` cannot be
   taken on this 64-bit build: after the first comparison is false, `par_count`
   cannot exceed `UINT32_MAX`, which is smaller than the second bound. This is a
   branch-coverage limitation, not an additional uncovered source line. The
   relevant `UINT32_MAX` guard is exercised by the existing overflow test.

The global `make coverage` command additionally reports unrelated modules, some
of which do not yet have full coverage. Use the scoped command above to inspect
semantic coverage without hiding that project-wide result.

## Scope of the result

Coverage of the current implementation does not establish complete IFJ26
conformance. The still-unimplemented main-function validation, implicit function
results, return-type inference and recursive-call restrictions remain separate
implementation work. These tests do not assert that accepting those incomplete
cases is correct language behaviour. The previously deferred ownership leaks
are not fixed by this test change.
