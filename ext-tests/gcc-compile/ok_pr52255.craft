// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr52255.c
// tags: portable c89
// c-note: var-global accesses and array indexing are inside unsafe;
// c-note: ++b and the |= 1 on c[0] are sequenced explicitly.
var a: i32 = 0;
var b: i32 = 0;
var c: [10]i32 = [0, ..];
var d: [10]i32 = [0, ..];
fn foo() -> void {
    unsafe {
        for (a = 1; a <= 4; a += 1) {
            d[a as usize] = d[1 as usize];
        }
        while (b != 0) {
            b += 1;
            c[0 as usize] = c[0 as usize] | 1;
        }
    }
}
