// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr41181.c
// tags: portable c89 gcc-ext needs-libc
// c-note: dg target/stack lines are dropped (no code meaning here).
// c-note: __builtin_memcpy becomes memcpy (extern "C"). best_paths is
// c-note: a pointer to [250]c_char rows; dst is formed in unsafe.
var paths: [1024]c_char = [0, ..];
extern "C" {
    fn memcpy(d: ptr void, s: ptr const void, n: usize) -> ptr void;
}
fn x264_slicetype_path(best_paths: ptr [250]c_char, n: i32, length: i32) -> void {
    var dst: ptr void = null;
    var src: ptr const void = null;
    unsafe {
        var bp: ptr c_char = best_paths as ptr c_char;
        var d0: ptr c_char = bp + ((n as usize) * (250 as usize));
        var s0: ptr c_char = (&paths[0]) as ptr c_char;
        dst = d0 as ptr void;
        src = s0 as ptr const void;
    }
    memcpy(dst, src, length as usize);
}
fn x264_slicetype_analyse(n: i32, length: i32) -> void {
    var best_paths: [250][250]c_char = [[0, ..], ..];
    x264_slicetype_path((&best_paths[0]) as ptr [250]c_char, n, length);
}
