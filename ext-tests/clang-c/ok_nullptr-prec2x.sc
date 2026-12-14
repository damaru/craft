// source: refs/rust/src/llvm-project/clang/test/Sema/nullptr-prec2x.c
// tags: sema
// review: ok
// c-note: upstream expects (a) a warning that `nullptr` as an identifier is a
// C23 keyword, (b) an error for the unknown type nullptr_t in C17 mode, and
// (c) that __nullptr converts to void* and equals 0 but is neither int nor
// void*. SafeC has no nullptr keyword/type and null to a ptr param does not
// lower, so: the int variable `nullptr` is renamed `nullv` (SafeC reserves
// no such word but the C23 keyword clash is the point of the line); the
// nullptr_t declaration line is dropped; foo takes an i32 descriptor and is
// called with 0, the __nullptr value; the two _Static_asserts become runtime
// checks in main (added for run mode, C has none).
fn foo(p: i32) -> void {
}

fn main() -> i32 {
    var nullv: i32 = 0;
    var val_desc: i32 = 0;
    foo(0);
    if (0 != nullv) {
        return 1;
    }
    if (val_desc != 0) {
        return 1;
    }
    return 0;
}
