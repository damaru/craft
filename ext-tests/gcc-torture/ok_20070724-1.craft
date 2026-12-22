// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20070724-1.c
// tags: portable c89 needs-libc
// c-note: the octal escape \235 is decimal 157; both globals are never
// c-note: written after initialisation so they are const.
const magic: [2]c_uchar = [157 as c_uchar, 0 as c_uchar];
const value: c_uchar = 157 as c_uchar;
extern "C" {
    fn abort() -> void;
}
fn main() -> i32 {
    if (value != magic[0]) {
        abort();
    }
    return 0;
}
