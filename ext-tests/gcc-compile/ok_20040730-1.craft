// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20040730-1.c
// tags: portable c89
// c-note: extern dev_roles[] given concrete [1024]c_ushort storage.
// c-note: Second loop counter renamed i2 (a second for(var i) in one
// c-note: block is a redeclaration). Indexed loads/stores sequenced
// c-note: inside unsafe; 0xfffe spelled decimal 65534.
var dev_roles: [1024]c_ushort = [0, ..];
fn super_1_sync(rdev2: ptr i32) -> void {
    var max_dev: i32 = 0;
    for (var i: i32 = 0; i < 20; i += 1) {
        var v: i32 = 0;
        unsafe {
            v = rdev2[i as usize];
        }
        if (v > max_dev) {
            max_dev = v;
        }
    }
    for (var i2: i32 = 0; i2 < max_dev; i2 += 1) {
        unsafe {
            dev_roles[max_dev as usize] = 65534 as c_ushort;
        }
    }
}
