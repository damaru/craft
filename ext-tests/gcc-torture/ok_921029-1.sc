// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/921029-1.c
// tags: portable c99 needs-libc
// c-note: The file-scope ULL globals are written inside unsafe in
// c-note: build (E401 at item scope otherwise). Large expected
// c-note: values and the 0xFFFFFFFF long arguments go through u64
// c-note: locals (E313 in c_long/c_ulonglong literals).
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}

type ull = c_ulonglong;
var back: ull = 0;
var hpart: ull = 0;
var lpart: ull = 0;
fn build(h: c_long, l: c_long) -> ull {
    var hv: ull = h as ull;
    var lv: ull = l as ull;
    var masku: u64 = 4294967295;
    var mask: ull = masku as ull;
    unsafe {
        hpart = hv << 32;
        lpart = lv & mask;
        back = hpart | lpart;
        return back;
    }
}
fn main() -> i32 {
    var z: c_long = 0;
    var one: c_long = 1;
    var mxu: u64 = 4294967295;
    var mx: c_long = mxu as c_long;
    var mx1u: u64 = 4294967294;
    var mx1: c_long = mx1u as c_long;
    var eu: u64 = 0;
    eu = 0x0000000000000001;
    if (build(z, one) != (eu as ull)) { abort(); }
    eu = 0x0000000000000000;
    if (build(z, z) != (eu as ull)) { abort(); }
    eu = 0x00000000FFFFFFFF;
    if (build(z, mx) != (eu as ull)) { abort(); }
    eu = 0x00000000FFFFFFFE;
    if (build(z, mx1) != (eu as ull)) { abort(); }
    eu = 0x0000000100000001;
    if (build(one, one) != (eu as ull)) { abort(); }
    eu = 0x0000000100000000;
    if (build(one, z) != (eu as ull)) { abort(); }
    eu = 0x00000001FFFFFFFF;
    if (build(one, mx) != (eu as ull)) { abort(); }
    eu = 0x00000001FFFFFFFE;
    if (build(one, mx1) != (eu as ull)) { abort(); }
    eu = 0xFFFFFFFF00000001;
    if (build(mx, one) != (eu as ull)) { abort(); }
    eu = 0xFFFFFFFF00000000;
    if (build(mx, z) != (eu as ull)) { abort(); }
    eu = 0xFFFFFFFFFFFFFFFF;
    if (build(mx, mx) != (eu as ull)) { abort(); }
    eu = 0xFFFFFFFFFFFFFFFE;
    if (build(mx, mx1) != (eu as ull)) { abort(); }
    exit(0);
    return 0;
}
