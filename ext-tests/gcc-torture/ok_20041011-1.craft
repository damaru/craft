// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20041011-1.c
// tags: portable c89 needs-libc needs-cpp gcc-ext
// c-note: the MULTI X-macro is expanded once in build_one (locals x1-x30
// c-note: copy gvol in and back out, as the macro does); the eleven
// c-note: BUILD_TEST functions become thin wrappers passing their N
// c-note: (negated values wrap in ull). ~0ULL is (0 as ull) - 1 and
// c-note: 0xffffffffULL is built from 16-bit chunks, as literals above
// c-note: i32 range are rejected. noinline attributes are dropped and
// c-note: volatile on gvol is dropped; all gvol/gull accesses are unsafe.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
type ull = c_ulonglong;
var gvol: [32]i32 = [0, ..];
var gull: ull = 0;
fn build_one(var n: i32, var x: ull, add: ull) -> ull {
    unsafe {
        while (n != 0) {
            var x1: i32 = gvol[1];
            var x2: i32 = gvol[2];
            var x3: i32 = gvol[3];
            var x4: i32 = gvol[4];
            var x5: i32 = gvol[5];
            var x6: i32 = gvol[6];
            var x7: i32 = gvol[7];
            var x8: i32 = gvol[8];
            var x9: i32 = gvol[9];
            var x10: i32 = gvol[10];
            var x11: i32 = gvol[11];
            var x12: i32 = gvol[12];
            var x13: i32 = gvol[13];
            var x14: i32 = gvol[14];
            var x15: i32 = gvol[15];
            var x16: i32 = gvol[16];
            var x17: i32 = gvol[17];
            var x18: i32 = gvol[18];
            var x19: i32 = gvol[19];
            var x20: i32 = gvol[20];
            var x21: i32 = gvol[21];
            var x22: i32 = gvol[22];
            var x23: i32 = gvol[23];
            var x24: i32 = gvol[24];
            var x25: i32 = gvol[25];
            var x26: i32 = gvol[26];
            var x27: i32 = gvol[27];
            var x28: i32 = gvol[28];
            var x29: i32 = gvol[29];
            var x30: i32 = gvol[30];
            gvol[1] = x1;
            gvol[2] = x2;
            gvol[3] = x3;
            gvol[4] = x4;
            gvol[5] = x5;
            gvol[6] = x6;
            gvol[7] = x7;
            gvol[8] = x8;
            gvol[9] = x9;
            gvol[10] = x10;
            gvol[11] = x11;
            gvol[12] = x12;
            gvol[13] = x13;
            gvol[14] = x14;
            gvol[15] = x15;
            gvol[16] = x16;
            gvol[17] = x17;
            gvol[18] = x18;
            gvol[19] = x19;
            gvol[20] = x20;
            gvol[21] = x21;
            gvol[22] = x22;
            gvol[23] = x23;
            gvol[24] = x24;
            gvol[25] = x25;
            gvol[26] = x26;
            gvol[27] = x27;
            gvol[28] = x28;
            gvol[29] = x29;
            gvol[30] = x30;
            x += add;
            n -= 1;
        }
        return x;
    }
}
fn t1(n: i32, x: ull) -> ull {
    return build_one(n, x, ((0 as ull) - (2048 as ull)));
}
fn t2(n: i32, x: ull) -> ull {
    return build_one(n, x, ((0 as ull) - (513 as ull)));
}
fn t3(n: i32, x: ull) -> ull {
    return build_one(n, x, ((0 as ull) - (512 as ull)));
}
fn t4(n: i32, x: ull) -> ull {
    return build_one(n, x, ((0 as ull) - (511 as ull)));
}
fn t5(n: i32, x: ull) -> ull {
    return build_one(n, x, ((0 as ull) - (1 as ull)));
}
fn t6(n: i32, x: ull) -> ull {
    return build_one(n, x, (1 as ull));
}
fn t7(n: i32, x: ull) -> ull {
    return build_one(n, x, (511 as ull));
}
fn t8(n: i32, x: ull) -> ull {
    return build_one(n, x, (512 as ull));
}
fn t9(n: i32, x: ull) -> ull {
    return build_one(n, x, (513 as ull));
}
fn t10(n: i32, x: ull) -> ull {
    unsafe {
        return build_one(n, x, gull);
    }
}
fn t11(n: i32, x: ull) -> ull {
    unsafe {
        return build_one(n, x, (0 as ull) - gull);
    }
}
fn neg(x: ull) -> ull {
    return (0 as ull) - x;
}
fn main() -> i32 {
    var mall: ull = (0 as ull) - (1 as ull);
    var low32: ull = ((65535 as ull) << 16) | (65535 as ull);
    unsafe {
        gull = 100 as ull;
        if (t1(3, mall) != (((0 as ull) - (2048 as ull)) * (3 as ull)) - (1 as ull)) {
            abort();
        }
        if (t1(3, low32) != (((0 as ull) - (2048 as ull)) * (3 as ull)) + low32) {
            abort();
        }
        if (t2(3, mall) != (((0 as ull) - (513 as ull)) * (3 as ull)) - (1 as ull)) {
            abort();
        }
        if (t2(3, low32) != (((0 as ull) - (513 as ull)) * (3 as ull)) + low32) {
            abort();
        }
        if (t3(3, mall) != (((0 as ull) - (512 as ull)) * (3 as ull)) - (1 as ull)) {
            abort();
        }
        if (t3(3, low32) != (((0 as ull) - (512 as ull)) * (3 as ull)) + low32) {
            abort();
        }
        if (t4(3, mall) != (((0 as ull) - (511 as ull)) * (3 as ull)) - (1 as ull)) {
            abort();
        }
        if (t4(3, low32) != (((0 as ull) - (511 as ull)) * (3 as ull)) + low32) {
            abort();
        }
        if (t5(3, mall) != (((0 as ull) - (1 as ull)) * (3 as ull)) - (1 as ull)) {
            abort();
        }
        if (t5(3, low32) != (((0 as ull) - (1 as ull)) * (3 as ull)) + low32) {
            abort();
        }
        if (t6(3, mall) != ((1 as ull) * (3 as ull)) - (1 as ull)) {
            abort();
        }
        if (t6(3, low32) != ((1 as ull) * (3 as ull)) + low32) {
            abort();
        }
        if (t7(3, mall) != ((511 as ull) * (3 as ull)) - (1 as ull)) {
            abort();
        }
        if (t7(3, low32) != ((511 as ull) * (3 as ull)) + low32) {
            abort();
        }
        if (t8(3, mall) != ((512 as ull) * (3 as ull)) - (1 as ull)) {
            abort();
        }
        if (t8(3, low32) != ((512 as ull) * (3 as ull)) + low32) {
            abort();
        }
        if (t9(3, mall) != ((513 as ull) * (3 as ull)) - (1 as ull)) {
            abort();
        }
        if (t9(3, low32) != ((513 as ull) * (3 as ull)) + low32) {
            abort();
        }
        if (t10(3, mall) != (gull * (3 as ull)) - (1 as ull)) {
            abort();
        }
        if (t10(3, low32) != (gull * (3 as ull)) + low32) {
            abort();
        }
        if (t11(3, mall) != (((0 as ull) - gull) * (3 as ull)) - (1 as ull)) {
            abort();
        }
        if (t11(3, low32) != (((0 as ull) - gull) * (3 as ull)) + low32) {
            abort();
        }
        if (neg(gull) != ((0 as ull) - (100 as ull))) {
            abort();
        }
    }
    exit(0);
    return 0;
}
