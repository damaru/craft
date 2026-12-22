# ext-tests — external test suites ported to Craft

Each sub-directory is one conformance area driven by
`compiler/tests/run.sh` (area = directory with a `mode` file and
`ok_`/`err_`/`trap_` tests). The normative C→Craft translation contract
lives in `TRANSLATION.md`; `survey.md` inventories the upstream
sources and the selection criteria; `tests.md` lists every test case
with provenance, source and destination files (regenerate with
`python3 ext-tests/gen-tests.py`).

| Area | Source | Cases | Status |
|---|---|---:|---|
| `c-tests/` | `refs/c-testsuite` (single-exec) | 220 | done, all passing |
| `gcc-torture/` | `refs/rust/src/gcc/.../gcc.c-torture/execute` | 1926 | done, 1741 passing, 185 skipped |
| `gcc-dg/` | `refs/rust/src/gcc/.../gcc.dg` (cpp, format) | 757 picked | 130/757 (cpp) |
| `clang-c/` | `refs/rust/src/llvm-project/clang/test` (C, Parser, Sema) | 1424 picked | done, 1424/1424 reviewed, all passing |
| `zig-tests/` | `refs/zig/test` (behavior, safety, errors, c) | 1303 | planned |
| `chibicc/` | `refs/chibicc/test` | 41 | done, 34 passing, 7 skipped |
| `8cc/` | `refs/8cc/test` | 43 | done, 42 passing, 1 skipped |
| `tinycc/` | `refs/tinycc/tests/tests2` | 151 | done, 112 passing, 39 skipped |
| `gcc-compile/` | `refs/rust/src/gcc/.../gcc.c-torture/compile` | 2017 | done, 1750 passing, 267 skipped |

Every area stays in `check` mode until `craft build` covers it, then flips
to `run` for the executable suites. Today `craft build` handles 136 of the
220 `c-tests` translations; see `TRANSLATION.md`, "Two levels of
acceptance".

## Running

```
sh ext-tests/run.sh                # all areas
sh ext-tests/run.sh -j 8           # parallel
sh ext-tests/<area>/run.sh         # one area
```