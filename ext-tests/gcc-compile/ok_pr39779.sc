// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr39779.c
// tags: portable c89
// c-note: the fn name test is reserved in SafeC and renamed test1.
// c-note: the shift count 0xdebecced exceeds the i32 and c_uint
// c-note: literal ranges, so it is composed from 16-bit chunks
// c-note: (0xdebe << 16) | 0xcced in a c_uint local. v1 is a var
// c-note: parameter because the body assigns to it.
fn test1(var v1: c_char) -> i32 {
    var sh: c_uint = ((57022 as c_uint) << (16 as c_uint)) | (52461 as c_uint);
    v1 = ((v1 as i32) >> (sh as i32)) as c_char;
    return v1 as i32;
}
