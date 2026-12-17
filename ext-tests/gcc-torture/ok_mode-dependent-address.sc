// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/mode-dependent-address.c
// tags: portable c99 needs-libc
// c-note: stdint types map to i8/i16/u32/u64/u8; restrict is dropped.
// c-note: The pointer parameters are copied to local pointers (a ptr
// c-note: parameter cannot be dereferenced on the left of an assignment)
// c-note: and all indexing is inside unsafe. The mixed-type expression is
// c-note: sequenced into i32/i64 intermediates with explicit casts; the
// c-note: final value is truncated to i8 as in C. Global arrays are
// c-note: accessed inside unsafe.
extern "C" {
    fn abort() -> void;
}
fn f883b(outp: ptr i8, p1: ptr i16, p2: ptr u32, p3: ptr u64, p4: ptr u8) -> void {
    var op: ptr i8 = outp;
    var a1: ptr i16 = p1;
    var a2: ptr u32 = p2;
    var a3: ptr u64 = p3;
    var a4: ptr u8 = p4;
    for (var idx: i32 = 0; idx < 96; idx += 1) {
        var v1: i16 = 0 as i16;
        var v2: u32 = 0 as u32;
        var v3: u64 = 0 as u64;
        var v4: u8 = 0 as u8;
        unsafe {
            v1 = a1[idx];
            v2 = a2[idx];
            v3 = a3[idx];
            v4 = a4[idx];
        }
        var lo: i32 = 1;
        if (((0 - 12) != 0) || (v4 != (0 as u8))) {
            lo = 1;
        } else {
            lo = 0;
        }
        var t: i32 = lo;
        if (lo >= (v1 as i32)) {
            t = v1 as i32;
        }
        var s: i32 = (t >> ((v2 & (31 as u32)) as i32)) ^ 1;
        var r: i64 = (((s - (0 - 32)) >> 7) | (0 - 5)) as i64;
        unsafe {
            op[idx] = ((r & (v3 as i64)) as i8);
        }
    }
}
var gresult: [96]i8 = [0 as i8, ..];
var garg1: [96]i16 = [0 as i16, ..];
var garg2: [96]u32 = [0 as u32, ..];
var garg3: [96]u64 = [0 as u64, ..];
var garg4: [96]u8 = [0 as u8, ..];
fn main() -> i32 {
    var correct: [96]i8 = [0x0 as i8, 0x1 as i8, 0x2 as i8, 0x3 as i8, 0x0 as i8, 0x1 as i8, 0x2 as i8, 0x3 as i8, 0x8 as i8, 0x9 as i8, 0xa as i8, 0xb as i8, 0x8 as i8, 0x9 as i8, 0xa as i8, 0xb as i8, 0x10 as i8, 0x11 as i8, 0x12 as i8, 0x13 as i8, 0x10 as i8, 0x11 as i8, 0x12 as i8, 0x13 as i8, 0x18 as i8, 0x19 as i8, 0x1a as i8, 0x1b as i8, 0x18 as i8, 0x19 as i8, 0x1a as i8, 0x1b as i8, 0x20 as i8, 0x21 as i8, 0x22 as i8, 0x23 as i8, 0x20 as i8, 0x21 as i8, 0x22 as i8, 0x23 as i8, 0x28 as i8, 0x29 as i8, 0x2a as i8, 0x2b as i8, 0x28 as i8, 0x29 as i8, 0x2a as i8, 0x2b as i8, 0x30 as i8, 0x31 as i8, 0x32 as i8, 0x33 as i8, 0x30 as i8, 0x31 as i8, 0x32 as i8, 0x33 as i8, 0x38 as i8, 0x39 as i8, 0x3a as i8, 0x3b as i8, 0x38 as i8, 0x39 as i8, 0x3a as i8, 0x3b as i8, 0x40 as i8, 0x41 as i8, 0x42 as i8, 0x43 as i8, 0x40 as i8, 0x41 as i8, 0x42 as i8, 0x43 as i8, 0x48 as i8, 0x49 as i8, 0x4a as i8, 0x4b as i8, 0x48 as i8, 0x49 as i8, 0x4a as i8, 0x4b as i8, 0x50 as i8, 0x51 as i8, 0x52 as i8, 0x53 as i8, 0x50 as i8, 0x51 as i8, 0x52 as i8, 0x53 as i8, 0x58 as i8, 0x59 as i8, 0x5a as i8, 0x5b as i8, 0x58 as i8, 0x59 as i8, 0x5a as i8, 0x5b as i8];
    for (var i: i32 = 0; i < 96; i += 1) {
        unsafe {
            garg1[i] = i as i16;
            garg2[i] = i as u32;
            garg3[i] = i as u64;
            garg4[i] = i as u8;
        }
    }
    unsafe {
        f883b((&gresult[0]) as ptr i8, (&garg1[0]) as ptr i16, (&garg2[0]) as ptr u32, (&garg3[0]) as ptr u64, (&garg4[0]) as ptr u8);
    }
    for (var j: i32 = 0; j < 96; j += 1) {
        var rv: i8 = 0 as i8;
        unsafe {
            rv = gresult[j];
        }
        if (rv != correct[j]) {
            abort();
        }
    }
    return 0;
}
