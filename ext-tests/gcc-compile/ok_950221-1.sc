// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/950221-1.c
// tags: portable c89
// c-note: the static local config becomes a file-scope var global;
// c-note: cp is pointed at it inside unsafe, v is read inside unsafe,
// c-note: and the field write/read through cp are inside unsafe.
struct atype {
    network: c_short
}
var v: c_short = -1;
var config: atype = atype { network: 0 };
fn f() -> void {
    var cp: ptr atype = null;
    var net: c_short = 0;
    unsafe {
        cp = (&config) as ptr atype;
    }
    var vv: c_short = 0;
    unsafe {
        vv = v;
    }
    var nv: c_short = 0;
    if ((vv as i32) == -1) {
        nv = 100 as c_short;
    } else {
        nv = vv;
    }
    unsafe {
        (*cp).network = nv;
        net = (*cp).network;
    }
}
