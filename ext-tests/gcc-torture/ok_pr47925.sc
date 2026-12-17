// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr47925.c
// tags: portable c89 needs-libc gcc-ext
// c-note: volatile on struct s and the field is dropped; foo's
// c-note: parameter ptr is renamed p (ptr is a type keyword); the
// c-note: empty asm volatile in bar is dropped (bar is a no-op);
// c-note: noinline attributes are dropped.
struct S { next: ptr S }
extern "C" {
    fn abort() -> void;
}
fn bar(ignored: i32, n: i32) -> void {
}
fn foo(p: ptr S, n: i32) -> i32 {
    var pp: ptr S = p;
    bar(0, n);
    for (var i: i32 = 0; i < n; i += 1) {
        unsafe {
            pp = (*pp).next;
        }
    }
    return 0;
}
fn main() -> i32 {
    var rec: S = S { next: null };
    unsafe {
        rec.next = (&rec) as ptr S;
    }
    foo((&rec) as ptr S, 10);
    return 0;
}
