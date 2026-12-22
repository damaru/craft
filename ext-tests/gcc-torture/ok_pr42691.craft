// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr42691.c
// tags: portable c99 needs-libc
// c-note: union _D_rep is renamed D_rep; the {{0,0,0,0x7ff0}}
// c-note: infinity bit pattern is kept as the rep array literal
// c-note: (little-endian rep[3] holds the exponent bits).
// c-note: Pointer parameters are copied to var locals (E003);
// c-note: pointer arithmetic and dereferences and union field
// c-note: reads are in unsafe. table + i becomes tp + (i as usize).
extern "C" {
    fn abort() -> void;
}
union D_rep {
    rep: [4]c_ushort,
    val: f64
}
fn add(key: ptr f64, table: ptr f64) -> i32 {
    var kp: ptr f64 = key;
    var tp: ptr f64 = table;
    var i: c_uint = 0;
    var deletedEntry: ptr f64 = null;
    while (true) {
        var entry: ptr f64 = null;
        var ev: f64 = 0.0;
        var kv: f64 = 0.0;
        unsafe {
            entry = tp + (i as usize);
            ev = *entry;
            kv = *kp;
        }
        if (ev == kv) {
            break;
        }
        var dinf: D_rep = D_rep { rep: [0, 0, 0, 32752] };
        var infv: f64 = 0.0;
        unsafe {
            infv = dinf.val;
        }
        if (ev != infv) {
            abort();
        }
        var dinf2: D_rep = D_rep { rep: [0, 0, 0, 32752] };
        var infv2: f64 = 0.0;
        unsafe {
            infv2 = dinf2.val;
        }
        if (infv2 == 0.0) {
            deletedEntry = entry;
        }
        i = (i + (1 as c_uint));
    }
    if (deletedEntry != null) {
        unsafe {
            *deletedEntry = 0.0;
        }
    }
    return 0;
}
fn main() -> i32 {
    var infinit: D_rep = D_rep { rep: [0, 0, 0, 32752] };
    var infv3: f64 = 0.0;
    unsafe {
        infv3 = infinit.val;
    }
    var table: [2]f64 = [infv3, 23.0];
    var key: f64 = 23.0;
    var ret: i32 = add((&key) as ptr f64, (&table[0]) as ptr f64);
    return ret;
}
