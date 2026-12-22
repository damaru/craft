// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/align-nest.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the local typedef/struct definitions move to item level; the
// c-note: VLA int i[n] is concretized to [2]i32 (the only call is
// c-note: foo(2)); the 1-bit field b becomes a plain c_uint; the packed
// c-note: and aligned(4) attributes are dropped.
struct myint_s { value: i32 }
struct S_s { iarr: [2]i32, b: c_uint, mi: myint_s }
fn foo(n: i32) -> void {
    var sarr: [2]S_s = [
        S_s { iarr: [0, 0], b: 0, mi: myint_s { value: 0 } },
        S_s { iarr: [0, 0], b: 0, mi: myint_s { value: 0 } },
    ];
    for (var k: i32 = 0; k < 2; k += 1) {
        sarr[k].mi.value = 0;
    }
}
fn main() -> i32 {
    foo(2);
    return 0;
}
