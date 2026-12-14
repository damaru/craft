// source: refs/rust/src/llvm-project/clang/test/Sema/builtins-gnu-mode.c
// tags: sema
// review: fixed E401 migration: 15 read-only globals `alloca`, `stpcpy`, `stpncpy`, ... (+12 more) became const; earlier review: main added (the file had no main and never linked)
// c-note: expected-no-diagnostics upstream (PR16138: a variable may reuse the
// name of a GNU/C99 library builtin in strict C99 mode). SafeC has no builtins,
// so the file is just the same list of global i32 variables.
const alloca: i32 = 0;
const stpcpy: i32 = 0;
const stpncpy: i32 = 0;
const strdup: i32 = 0;
const strndup: i32 = 0;
const index: i32 = 0;
const rindex: i32 = 0;
const bzero: i32 = 0;
const strcasecmp: i32 = 0;
const strncasecmp: i32 = 0;
const _exit: i32 = 0;
const _longjmp: i32 = 0;
const siglongjmp: i32 = 0;
const strlcpy: i32 = 0;
const strlcat: i32 = 0;

fn main() -> i32 {
    return alloca + stpcpy + stpncpy + strdup + strndup + index + rindex
        + bzero + strcasecmp + strncasecmp + _exit + _longjmp + siglongjmp
        + strlcpy + strlcat;
}
