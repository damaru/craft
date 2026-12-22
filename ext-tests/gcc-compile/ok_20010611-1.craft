// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20010611-1.c
// tags: portable c89
// c-note: wchar_t is c_long and __FILE/_IO_FILE are the one struct
// c-note: _IO_FILE (typedefs dropped, underlying types used); the fgetws
// c-note: prototype is dropped in favour of the definition; (wchar_t*)0
// c-note: becomes null.
struct _IO_FILE {
    _flags: i32,
}
fn fgetws(buf: ptr c_long, n: i32, fp: ptr _IO_FILE) -> ptr c_long {
    return null;
}