// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/ieee/minuszero.c
// tags: portable c89 needs-libc
// c-note: sizeof(double)/sizeof(short) resolves to 4; the union type is
// c-note: named U; union accesses are inside unsafe.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
union Uz { d: f64, i: [4]c_ushort }
fn main() -> i32 {
    var u: Uz = Uz { d: 0.0 };
    var av: i32 = 0;
    var bv: i32 = 0 - 5;
    unsafe {
        u.d = (av as f64) / (bv as f64);
    }
    for (var j: i32 = 0; j < 4; j += 1) {
        var v: c_ushort = 0 as c_ushort;
        unsafe {
            v = u.i[j];
        }
        if (v == (32768 as c_ushort)) {
            exit(0);
        }
    }
    abort();
    return 0;
}
