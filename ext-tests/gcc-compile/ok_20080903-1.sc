// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20080903-1.c
// tags: portable c89
// c-note: the dg-require-stack-size line is dropped (a harness
// c-note: option). The (char *)b - c pointer difference is computed
// c-note: with usize casts inside unsafe and narrowed to c_ushort
// c-note: for the length field; the uninitialised a is null here.
struct bar {
    length: c_ushort
}
fn dummy() -> i32 {
    var c_arr: [4096]c_char = [0, ..];
    var a: ptr bar = null;
    var b: ptr bar = null;
    var cp: ptr c_char = null;
    cp = (&c_arr[0 as usize]) as ptr c_char;
    unsafe {
        (*a).length = (((b as usize) - (cp as usize)) as c_ushort);
    }
    return 0;
}
