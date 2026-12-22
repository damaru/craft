// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20001108-1.c
// tags: portable c99 needs-libc
// c-note: sum is var because += updates it. The C casts (long long)(long)sum
// c-note: and x conversions are explicit as casts; 2LL/-3/-4LL/2ULL/3/8ULL lose
// c-note: their suffixes and get explicit target-type casts at the call sites.
extern "C" {
    fn abort() -> void;
    fn exit(code: i32) -> void;
}
fn signed_poly(var sum: c_longlong, x: c_long) -> c_longlong {
    sum += (((sum as c_long) as c_longlong) * (x as c_longlong)) as c_longlong;
    return sum;
}
fn unsigned_poly(var sum: c_ulonglong, x: c_ulong) -> c_ulonglong {
    sum += (((sum as c_ulong) as c_ulonglong) * (x as c_ulonglong)) as c_ulonglong;
    return sum;
}
fn main() -> i32 {
    if (signed_poly(2 as c_longlong, (-3) as c_long) != ((-4) as c_longlong)) {
        abort();
    }
    if (unsigned_poly(2 as c_ulonglong, 3 as c_ulong) != (8 as c_ulonglong)) {
        abort();
    }
    exit(0);
    return 0;
}
