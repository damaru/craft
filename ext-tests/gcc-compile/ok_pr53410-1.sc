// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr53410-1.c
// tags: portable c89
// c-note: (a || d) is a pointer-or-int truth test spelled in bool;
// c-note: the xor and equality are sequenced in i32. Globals in unsafe.
var a: ptr i32 = null;
var b: i32 = 0;
var c: i32 = 0;
var d: i32 = 0;
fn foo() -> void {
    unsafe {
        while (d <= 0) {
            var lhs: i32 = if ((a != null) || (d != 0)) { 1 } else { 0 };
            var rhs: i32 = if (((lhs ^ c) == 1)) { 1 } else { 0 };
            b = b & rhs;
            d += 1;
        }
    }
}
