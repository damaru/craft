// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr113210.c
// tags: portable c89
// c-note: var globals are accessed inside unsafe. while (++b > 256)
// c-note: is sequenced with the pre-increment explicit.
var a: c_uchar = 0;
var c: c_uchar = 0;
var b: c_ushort = 0;
fn foo() -> void {
    unsafe {
        var av: i32 = a as i32;
        c = ((av + 255) as c_uchar);
        b = c as c_ushort;
    }
    while (true) {
        var bv: c_ushort = 0;
        unsafe {
            b += 1;
            bv = b;
        }
        if (!(bv > 256)) {
            break;
        }
    }
}
