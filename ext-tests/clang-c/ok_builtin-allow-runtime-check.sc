// source: refs/rust/src/llvm-project/clang/test/Sema/builtin-allow-runtime-check.c
// tags: sema
// review: fixed E401 migration: 1 read-only global `str_g` became const
// c-note: upstream is -fsyntax-only -verify (x86_64 and aarch64): every
// __builtin_allow_runtime_check call except the two literal ones is an
// expected-error (too few/many args, non-literal arg, int arg, int result
// assigned to the char* global). An ok_ file must check clean, so the
// builtin becomes a stub fn(s: i32) -> i32 returning 0 (a non-zero return
// would make main return non-zero); the expected-error arities normalise
// to one argument; string literals become the integer handle 0 (str has
// no ptr conversion here); the extern const char* global becomes an i32
// item (local/global ptr does not lower, and null to a ptr param does not
// lower either) and the int-to-pointer assignment to it is dropped.
// main is upstream's, kept, and returns r (still 0).
fn builtin_allow_runtime_check(s: i32) -> i32 { return 0; }

const str_g: i32 = 0;

fn main() -> i32 {
    var r: i32 = 0;
    r |= builtin_allow_runtime_check(0);
    r |= builtin_allow_runtime_check(str_g);
    r |= builtin_allow_runtime_check(5);
    r |= builtin_allow_runtime_check(0);
    r |= builtin_allow_runtime_check(0);
    r |= builtin_allow_runtime_check(0);
    r |= builtin_allow_runtime_check(0);
    return r;
}
