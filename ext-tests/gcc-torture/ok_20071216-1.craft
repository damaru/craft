// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20071216-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __attribute__((noinline)) is dropped; C long is c_long;
// c-note: (unsigned long)b < -4095L converts -4095 to c_ulong
// c-note: explicitly; reads/writes of the global x are inside unsafe.
var x: i32 = 0;
extern "C" {
    fn abort() -> void;
}
fn bar() -> i32 {
    unsafe {
        return x;
    }
}
fn foo() -> c_long {
    var b: c_long = bar() as c_long;
    if ((b as c_ulong) < (((0 as c_long) - (4095 as c_long)) as c_ulong)) {
        return b;
    }
    if (((0 as c_long) - b) != (38 as c_long)) {
        b = -2 as c_long;
    }
    return b + (1 as c_long);
}
fn main() -> i32 {
    unsafe {
        x = 26;
        if (foo() != (26 as c_long)) {
            abort();
        }
        x = -39;
        if (foo() != (-1 as c_long)) {
            abort();
        }
        x = -38;
        if (foo() != (-37 as c_long)) {
            abort();
        }
    }
    return 0;
}
