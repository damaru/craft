// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr22061-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the -fpermissive VLA test is concretized to the sizes actually
// c-note: used: N is 4 when alloca/memset/bar run, so the allocation is a
// c-note: local [8]c_char buffer (alloca becomes a local), memset keeps
// c-note: the 2 * N size, and bar(char a[2][N]) becomes a flat ptr c_char
// c-note: write at offset 4 (row 1, column 0). The final check
// c-note: N[(char *)x] == N reads that byte. File-scope var N is
// c-note: accessed inside unsafe.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
    fn memset(d: ptr void, c: c_int, n: usize) -> ptr void;
}
var nv_glob: i32 = 1;
fn bar(a: ptr c_char) -> void {
    var ap: ptr c_char = a;
    var nv: i32 = 0;
    unsafe { nv = nv_glob; }
    unsafe { ap[4] = nv as c_char; }
}
fn main() -> i32 {
    unsafe { nv_glob = 4; }
    var buf: [8]c_char = [0, ..];
    var nn: i32 = 0;
    unsafe { nn = nv_glob; }
    memset((&buf[0]) as ptr void, 0, ((nn * 2) as usize));
    bar((&buf[0]) as ptr c_char);
    var bv: i32 = 0;
    unsafe {
        bv = buf[4] as i32;
        nn = nv_glob;
    }
    if (bv != nn) { abort(); }
    exit(0);
    return 0;
}
