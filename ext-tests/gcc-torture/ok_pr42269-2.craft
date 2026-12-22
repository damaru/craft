// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr42269-2.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __attribute__((noinline)) is dropped. The unsigned
// c-note: short global s (0xffff, composed through a u32 const,
// c-note: E313) is never written, so it is a const global; the
// c-note: (short)s conversion and the widening to long long use as.
// c-note: main's return of the boolean becomes an i32 cast.
const sv: u32 = 0xffff;
const s_g: c_ushort = sv as c_ushort;
fn foo(s: c_ushort) -> c_longlong {
    return (s as c_short) as c_longlong;
}
fn main() -> i32 {
    return ((foo(s_g) + (1 as c_longlong)) != (0 as c_longlong)) as i32;
}
