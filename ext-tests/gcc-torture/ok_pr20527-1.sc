// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr20527-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the noinline attribute is dropped. Pointer parameters are
// c-note: copied to locals and indexed only inside unsafe. The global
// c-note: array b is addressed inside unsafe in main; long is c_long.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn f(limit: ptr c_long, base: ptr c_long, min_len: c_long, max_len: c_long) -> void {
    var lim: ptr c_long = limit;
    var bas: ptr c_long = base;
    var vec: c_long = 0;
    var i: c_long = min_len;
    while (i <= max_len) {
        unsafe {
            vec += bas[((i + 1) as usize)] - bas[(i as usize)];
            lim[(i as usize)] = vec - 1;
        }
        i += 1;
    }
}
var b_glob: [4]c_long = [1, 5, 11, 23];
fn main() -> i32 {
    var l: [3]c_long = [0, ..];
    var bp: ptr c_long = null;
    unsafe { bp = (&b_glob[0]) as ptr c_long; }
    f((&l[0]) as ptr c_long, bp, 0, 2);
    if (l[0] != 3 || l[1] != 9 || l[2] != 21) { abort(); }
    exit(0);
    return 0;
}
