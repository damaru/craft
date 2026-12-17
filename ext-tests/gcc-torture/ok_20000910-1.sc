// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20000910-1.c
// tags: portable c89 needs-libc
// c-note: function-local static a becomes a file-scope var array; sizeof(a)/
// c-note: sizeof(*a) is 3 (spelled with types where needed). The post-decrement
// c-note: condition i-- > a is sequenced as: save old, decrement i, test
// c-note: old > a, then call foo(i). Pointer ops are inside unsafe. foo/bar/
// c-note: baz prototypes are dropped by defining them before main.
var a: [3]i32 = [0, 1, 2];
extern "C" {
    fn abort() -> void;
    fn exit(code: i32) -> void;
}
fn baz(i: i32, j: i32) -> void {
    if (i != j) {
        abort();
    }
}
fn bar(i: i32) -> void {
    baz(i, i);
}
fn foo(i: ptr i32) -> void {
    unsafe {
        bar(*i);
    }
}
fn main() -> i32 {
    var i: ptr i32 = null;
    var a0: ptr i32 = null;
    unsafe {
        a0 = (&a[0]) as ptr i32;
        i = a0 + 3;
        while true {
            var old: ptr i32 = i;
            i = i - 1;
            if (!(old > a0)) {
                break;
            }
            foo(i);
        }
    }
    exit(0);
    return 0;
}
