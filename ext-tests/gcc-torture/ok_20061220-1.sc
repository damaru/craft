// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20061220-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the nested functions are inlined into their callers (SafeC has
// c-note: no nested functions); the empty asm volatile statements with
// c-note: register/memory constraints on x have no SafeC equivalent and
// c-note: are dropped (the asm bodies are empty and change nothing).
extern "C" {
    fn abort() -> void;
}
fn foo() -> i32 {
    var x: c_uint = 0 as c_uint;
    x = 254 as c_uint;
    return x as i32;
}
fn bar() -> i32 {
    var x: c_uint = 0 as c_uint;
    x += 4 as c_uint;
    return x as i32;
}
fn baz() -> i32 {
    var x: c_uint = 0 as c_uint;
    x += 4 as c_uint;
    x += 4 as c_uint;
    return x as i32;
}
fn main() -> i32 {
    if (foo() != 254 || bar() != 4 || baz() != 8) {
        abort();
    }
    return 0;
}
