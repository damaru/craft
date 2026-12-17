// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr114552.c
// tags: portable c89 gcc-ext
// c-note: the packed attribute is dropped (no layout is measured; the
// c-note: struct is only passed by value); the empty asm memory barrier
// c-note: in foo is dropped; noinline dropped.
struct packed_s { b: c_short, c: i32 }
struct carry_s { b: packed_s, e: i32 }
const kk: carry_s = carry_s { b: packed_s { b: 1, c: 0 }, e: 0 };
fn foo() -> void {
}
fn bar(n: packed_s) -> void {
    foo();
}
fn main() -> i32 {
    bar(kk.b);
    return 0;
}
