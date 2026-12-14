// source: refs/rust/src/llvm-project/clang/test/Sema/negative-shift-wrapv.c
// tags: sema
// review: fixed added the missing main (the file did not link) checking the -2 result
// c-note: expected-no-diagnostics upstream under -fwrapv: `-1 << 1` must not
// warn. SafeC's integer arithmetic wraps (mod 2^n) like -fwrapv, so the shift
// translates directly; the i32 result is -2. C has no main, so main is
// added: it checks the -2 result and returns 0.
fn shift_test() -> i32 {
    var i: i32 = 0;
    i = -1 << 1;
    return i;
}

fn main() -> i32 {
    if (shift_test() != -2) {
        return 1;
    }
    return 0;
}
