// source: refs/rust/src/llvm-project/clang/test/Sema/uninit-variables-riscv-vector.c
// tags: sema
// review: ok
// c-note: upstream is -verify for -Wuninitialized on RISC-V vector variables
// used before assignment. SafeC needs initialised locals, so the RVV types are
// lane-field structs (array returns emit invalid C) initialised to zero, the vxor/vle intrinsics are stubs, and
// the pointer parameter is an i32 descriptor. main is added.
struct rvv_int32m1 { e0: i32, e1: i32, e2: i32, e3: i32 }

fn vxor(a: rvv_int32m1, b: rvv_int32m1, vl: c_long) -> rvv_int32m1 {
    return rvv_int32m1 { e0: a.e0 ^ b.e0, e1: a.e1 ^ b.e1, e2: a.e2 ^ b.e2, e3: a.e3 ^ b.e3 };
}

fn vle(p: i32, vl: c_long) -> rvv_int32m1 {
    return rvv_int32m1 { e0: 0, e1: 0, e2: 0, e3: 0 };
}

fn test1(input: i32, vl: c_long) -> i32 {
    var x: rvv_int32m1 = rvv_int32m1 { e0: 0, e1: 0, e2: 0, e3: 0 };
    var y: rvv_int32m1 = rvv_int32m1 { e0: 0, e1: 0, e2: 0, e3: 0 };
    var z: rvv_int32m1 = rvv_int32m1 { e0: 0, e1: 0, e2: 0, e3: 0 };
    var w: rvv_int32m1 = rvv_int32m1 { e0: 0, e1: 0, e2: 0, e3: 0 };
    var xx: rvv_int32m1 = vxor(x, x, vl);
    var yy: rvv_int32m1 = vxor(y, y, vl);
    var zz: rvv_int32m1 = vxor(z, z, vl);
    var ww: rvv_int32m1 = vxor(w, w, vl);
    var bigx: rvv_int32m1 = vle(input, vl);
    bigx = vxor(bigx, bigx, vl);
    return xx.e0 + yy.e0 + zz.e0 + ww.e0 + bigx.e0;
}

fn main() -> i32 {
    return test1(0, 4);
}
