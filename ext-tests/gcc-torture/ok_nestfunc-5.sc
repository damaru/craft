// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/nestfunc-5.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the GNU nested function do_goto and its goto to the
// c-note: enclosing __label__ l1 (and the trampoline) become a
// c-note: return code: mode 1 is do_goto; recursive_fn returns 1
// c-note: when it runs, which the n == 3 frame turns into the l1
// c-note: exit(0) branch. mode 0 is abort.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn rec_fn(n: i32, mode: i32) -> i32 {
    if (n == 3) {
        var r: i32 = rec_fn(n - 1, 1);
        if (r != 0) {
            exit(0);
        }
        return 0;
    }
    if (n > 0) {
        return rec_fn(n - 1, mode);
    }
    if (mode == 1) {
        return 1;
    }
    abort();
    return 0;
}
fn main() -> i32 {
    var r: i32 = rec_fn(10, 0);
    abort();
    return 0;
}
