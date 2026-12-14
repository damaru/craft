// source: refs/zig/test/c/stdlib/drand48.zig
// tags: portable zig needs-libc c99
// c-note: std.c erand48/jrand48/nrand48/srand48 family modelled via hand externs; approximate float and slice equality become tolerance checks and element checks, expect failures become return 1
extern "C" {
    fn erand48(xsubi: ptr c_ushort) -> f64;
    fn jrand48(xsubi: ptr c_ushort) -> c_long;
    fn nrand48(xsubi: ptr c_ushort) -> c_long;
    fn srand48(seedval: c_long) -> void;
    fn lrand48() -> c_long;
}

fn approx_ok0004(a: f64, b: f64) -> bool {
    var d: f64 = a - b;
    if (d < 0.0) {
        d = 0.0 - d;
    }
    if (d <= 0.0005) {
        return true;
    }
    return false;
}

fn main() -> i32 {
    var xsubi: [3]c_ushort = [37174, 64810, 11603];
    var xp: ptr c_ushort = raw_ptr(xsubi);
    var v0: f64 = erand48(xp);
    if (!approx_ok0004(v0, 0.8965)) {
        return 1;
    }
    if (xsubi[0] != 22537) {
        return 1;
    }
    if (xsubi[1] != 47966) {
        return 1;
    }
    if (xsubi[2] != 58735) {
        return 1;
    }
    var v1: f64 = erand48(xp);
    if (!approx_ok0004(v1, 0.3375)) {
        return 1;
    }
    if (xsubi[0] != 37344) {
        return 1;
    }
    if (xsubi[1] != 32911) {
        return 1;
    }
    if (xsubi[2] != 22119) {
        return 1;
    }
    var jx: [3]c_ushort = [25175, 11052, 45015];
    var jp: ptr c_ushort = raw_ptr(jx);
    var j0: c_long = jrand48(jp);
    var ej0: c_long = 1699503220;
    if (j0 != ej0) {
        return 1;
    }
    if (jx[0] != 2326) {
        return 1;
    }
    if (jx[1] != 23668) {
        return 1;
    }
    if (jx[2] != 25932) {
        return 1;
    }
    var nx: [3]c_ushort = [546, 33817, 23389];
    var np: ptr c_ushort = raw_ptr(nx);
    var n0: c_long = nrand48(np);
    var en0: c_long = 914920692;
    if (n0 != en0) {
        return 1;
    }
    if (nx[0] != 29829) {
        return 1;
    }
    if (nx[1] != 10728) {
        return 1;
    }
    if (nx[2] != 27921) {
        return 1;
    }
    srand48(4);
    var lr: c_long = lrand48();
    var elr: c_long = 1404534344;
    if (lr != elr) {
        return 1;
    }
    return 0;
}
