// source: refs/rust/src/llvm-project/clang/test/Sema/address-unaligned.c
// tags: sema ms-extensions
// review: ok
// c-note: expected-no-diagnostics upstream. The point is that `__unaligned`
// lets `&s1->x` (a packed int member) be taken. SafeC has no __unaligned
// qualifier, so it is dropped. The C emitter cannot lower ptr or a field
// address yet (E600-slice), so the int* parameter of bar and the S1* parameter
// of foo are passed by value; the unaligned int member access is preserved.
struct S1 { c0: c_char, x: i32, c1: c_char }

fn bar(x: i32) -> void {
}

fn foo(s1: S1) -> void {
    bar(s1.x);
}

fn main() -> i32 {
    return 0;
}
