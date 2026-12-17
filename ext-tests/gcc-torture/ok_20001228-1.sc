// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20001228-1.c
// tags: portable c89 needs-libc
// c-note: sizeof(unsigned) is 4 so the union array field is [4]c_char; the
// c-note: anonymous union is named U. volatile is dropped in foo2. Union field
// c-note: writes/reads and array indexing are inside unsafe; u.a[0] char is
// c-note: cast to i32 on return.
union U {
    a: [4]c_char,
    b: c_uint,
}
extern "C" {
    fn abort() -> void;
    fn exit(code: i32) -> void;
}
fn foo1() -> i32 {
    var u: U = U { b: 0 };
    unsafe {
        u.b = 1 as c_uint;
        return u.a[0] as i32;
    }
}
fn foo2() -> i32 {
    var u: U = U { b: 0 };
    unsafe {
        u.b = 1 as c_uint;
        return u.a[0] as i32;
    }
}
fn main() -> i32 {
    if (foo1() != foo2()) {
        abort();
    }
    exit(0);
    return 0;
}
