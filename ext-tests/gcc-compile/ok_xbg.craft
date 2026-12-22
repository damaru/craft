// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/xbg.c
// tags: portable c89
// c-note: the typedef short type becomes type_s (type is reserved);
// c-note: the sp[a] reads are inside unsafe.
type type_s = c_short;
fn foo(sp: ptr type_s, a: i32) -> i32 {
    var t: type_s = 0;
    var i: i32 = 0;
    unsafe {
        t = sp[a as usize];
        i = (sp[a as usize] as type_s) as i32;
    }
    if (i != 0) {
        return 0;
    }
    return t as i32;
}
