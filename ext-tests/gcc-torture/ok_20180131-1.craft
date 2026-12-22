// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20180131-1.c
// tags: portable c99 needs-libc gcc-ext
// c-note: __attribute__((noclone,noinline)) dropped; union field reads
// c-note: are in unsafe; 1 << sizeof(short) * 8 is folded to 1 << 16
// c-note: (sizeof(c_short) is 2) because sizeof takes a type only here.
extern "C" {
    fn abort() -> void;
}
union U { ss: c_short, us: c_ushort, x: i32 }
fn f(x: i32, y: i32, z: i32, a: i32, u: U) -> i32 {
    unsafe {
        return (((u.ss <= 0) as i32) + (u.us as i32));
    }
}
fn main() -> i32 {
    var u: U = U { ss: -1 };
    if (f(0, 0, 0, 0, u) != (1 << 16)) {
        abort();
    }
    return 0;
}
