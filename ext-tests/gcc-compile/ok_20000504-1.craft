// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20000504-1.c
// tags: portable c89
// c-note: the parameter named foo is renamed foop (it collides with the
// c-note: struct tag foo). The assignment-expression ret = foo->a = a is
// c-note: sequenced into a store then a read of the field.
struct foo {
    a: i32,
    b: i32
}
fn func(foop: ptr foo, a: i32) -> i32 {
    var ret: i32 = 0;
    var iszero: bool = false;
    unsafe {
        iszero = (*foop).b == 0;
    }
    if (iszero) {
        unsafe {
            (*foop).a = a;
            ret = (*foop).a;
        }
        if (a >= 0) {
            unsafe {
                (*foop).a = a;
            }
        }
        return ret;
    }
    return 0;
}
