// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20031201-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: 16-bit bit-fields become plain c_uint fields (every assigned
// c-note: value 32/8 fits, so masking is a no-op); noinline dropped.
// c-note: test_length/m/d/test_t0/test_t1 are never written, so const;
// c-note: the pointer global i is renamed iglob, C test() is renamed
// c-note: tst (test is a reserved identifier), and the static local
// c-note: washere moves to a file-scope var; do-while(test_t1) becomes a
// c-note: loop that runs f0 once then breaks when test_t1 is 0; all
// c-note: pointer field access and iglob access are inside unsafe.
struct s1 { e0: c_uint, e1: c_uint }
struct s2 { e0: c_uint, e1: c_uint }
struct io { i12: s1, i16: s2 }
const test_length: i32 = 2;
const m: i32 = 1;
const d: i32 = 1;
const test_t0: c_ulong = 0 as c_ulong;
const test_t1: c_ulong = 0 as c_ulong;
var iglob: ptr io = null;
var washere: i32 = 0;
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn f0() -> void {
    var iop: ptr io = null;
    unsafe {
        iop = iglob;
        var wv: i32 = washere;
        washere += 1;
        if (wv != 0 || (*iop).i12.e0 != (32 as c_uint) || (*iop).i16.e0 != (32 as c_uint)) {
            abort();
        }
    }
}
fn tst() -> void {
    var iop: ptr io = null;
    unsafe {
        iop = iglob;
        if ((*iop).i12.e0 != (8 as c_uint) || (*iop).i16.e0 != (8 as c_uint)) {
            abort();
        }
    }
    exit(0);
}
fn f1(port: ptr void) -> i32 {
    var fail_count: i32 = 0;
    var x0: s1 = s1 { e0: 0 as c_uint, e1: 0 as c_uint };
    var x1: s2 = s2 { e0: 0 as c_uint, e1: 0 as c_uint };
    unsafe {
        iglob = port as ptr io;
        x0.e0 = 32 as c_uint;
        x1.e0 = 32 as c_uint;
        (*iglob).i12 = x0;
        (*iglob).i16 = x1;
    }
    while (true) {
        f0();
        if (test_t1 == (0 as c_ulong)) {
            break;
        }
    }
    unsafe {
        x0.e0 = 8 as c_uint;
        x1.e0 = 8 as c_uint;
        (*iglob).i12 = x0;
        (*iglob).i16 = x1;
    }
    tst();
    if (m != 0) {
        var e: c_ulong = ((1000000000 as c_ulong) / (460800 as c_ulong)) * (test_length as c_ulong);
        var tlen: c_ulong = test_t1 - test_t0;
        if (((tlen - e) & (2147483647 as c_ulong)) > (1000 as c_ulong)) {
            f0();
        }
    }
    if (d != 0) {
        var e: c_ulong = ((1000000000 as c_ulong) / (460800 as c_ulong)) * (test_length as c_ulong);
        var tlen: c_ulong = test_t1 - test_t0;
        if (((tlen - e) & (2147483647 as c_ulong)) > (1000 as c_ulong)) {
            f0();
        }
    }
    return if (fail_count != 0) { 1 } else { 0 };
}
fn main() -> i32 {
    var io0: io = io { i12: s1 { e0: 0 as c_uint, e1: 0 as c_uint }, i16: s2 { e0: 0 as c_uint, e1: 0 as c_uint } };
    f1((&io0) as ptr void);
    abort();
    return 0;
}
