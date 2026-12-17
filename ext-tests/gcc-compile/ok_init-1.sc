// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/init-1.c
// tags: portable c89 gcc-ext
// c-note: The file-scope a[] element stores the address of a compound
// c-note: literal T3; an item-level initializer has no unsafe context, so
// c-note: the T3 literal and the T1 element start zero/null and the two
// c-note: pointer fields are filled inside unsafe in a helper function.
struct T1 { key: ptr c_char, value: ptr c_char }
struct T3 { typ: c_long, value: ptr c_char }
var lit: T3 = T3 { typ: 1, value: null };
var a: [1]T1 = [T1 { key: null, value: null }];
fn fill() -> void {
    var k: [1]c_char = ['\x00' as c_char];
    unsafe {
        lit.value = (1 as usize) as ptr c_char;
        a[0].key = (&k[0]) as ptr c_char;
        a[0].value = (&lit) as ptr c_char;
    }
}
