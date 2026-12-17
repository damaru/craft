// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20000801-2.c
// tags: portable c89 needs-libc
// c-note: fn test is renamed test_fn because test is a SafeC reserved word.
// c-note: node is var because the loop updates it; node->next is (*node).next
// c-note: inside unsafe. int truthiness is written as != 0 / == 0.
struct foo {
    next: ptr foo,
}
fn bar() -> i32 {
    return 0;
}
fn baz() -> i32 {
    return 0;
}
fn test_fn(var node: ptr foo) -> ptr foo {
    while (node != null) {
        if (bar() != 0 && baz() == 0) {
            break;
        }
        unsafe {
            node = (*node).next;
        }
    }
    return node;
}
fn main() -> i32 {
    var a: foo = foo { next: null };
    var b: foo = foo { next: null };
    var c: ptr foo = null;
    a.next = (&b) as ptr foo;
    b.next = null;
    c = test_fn((&a) as ptr foo);
    if (c != null) {
        abort();
    }
    exit(0);
    return 0;
}
extern "C" {
    fn abort() -> void;
    fn exit(code: i32) -> void;
}
