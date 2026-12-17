// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr39937.c
// tags: portable c89 gcc-ext
// c-note: the dg stack-size line is dropped. foo is declared in an
// c-note: extern block (__const/__restrict dropped). The identifier
// c-note: line is reserved in SafeC and renamed line_buf.
extern "C" {
    fn foo(s: ptr const c_char) -> i32;
}
fn read_anisou(line_buf: ptr c_char) -> void {
    var p: ptr c_char = null;
    unsafe {
        p = line_buf + 1;
    }
    var r: i32 = foo(p);
}
fn read_pdbfile() -> void {
    var line_buf: [4096]c_char = [0, ..];
    read_anisou((&line_buf[0]) as ptr c_char);
}
