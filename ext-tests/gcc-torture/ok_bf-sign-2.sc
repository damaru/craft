// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/bf-sign-2.c
// tags: portable c89 needs-libc
// c-note: bit-fields become plain zero fields; the C integer promotions the
// c-note: test checks are modelled explicitly per field: small fields are
// c-note: converted to i64 (signed int promotion), wide unsigned fields stay
// c-note: c_ulong/c_ulonglong so (v - 2) < 0 keeps its unsigned meaning.
// c-note: sizeof(int) is spelled sizeof(i32).

extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
struct X_s {
    u3: c_uint, s31: c_long, s32: c_long, u31: c_ulong, u32: c_ulong,
    ull3: c_ulonglong, ull35: c_ulonglong, u15: c_uint
}
const x: X_s = X_s {
    u3: 0 as c_uint, s31: 0 as c_long, s32: 0 as c_long,
    u31: 0 as c_ulong, u32: 0 as c_ulong,
    ull3: 0 as c_ulonglong, ull35: 0 as c_ulonglong, u15: 0 as c_uint
};
fn main() -> i32 {
    if ((x.u3 as i64) - 2 >= 0) {
        abort();
    }
    if ((x.s31 as i64) - 2 >= 0) {
        abort();
    }
    if ((x.s32 as i64) - 2 >= 0) {
        abort();
    }
    if ((x.u15 as i64) - 2 >= 0) {
        abort();
    }
    if (sizeof(i32) >= (4 as usize)) {
        if ((x.u31 as i64) - 2 >= 0) {
            abort();
        }
    } else {
        if ((x.u31 - (2 as c_ulong)) < (0 as c_ulong)) {
            abort();
        }
    }
    if ((x.u32 - (2 as c_ulong)) < (0 as c_ulong)) {
        abort();
    }
    if ((x.ull3 as i64) - 2 >= 0) {
        abort();
    }
    if ((x.ull35 - (2 as c_ulonglong)) < (0 as c_ulonglong)) {
        abort();
    }
    exit(0);
    return 0;
}
