// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr118362.c
// tags: portable c89
// c-note: Var globals are read and written inside unsafe via locals.
var a: i32 = 0;
var b: i32 = 0;
var c: [18]i32 = [0, ..];
fn foo() -> void {
    for (var i: i32 = 0; i < 8; i += 1) {
        var bv: i32 = 0;
        unsafe {
            bv = b;
        }
        if (bv != 0) {
            unsafe {
                var av: i32 = a;
                c[(((i * 2) + 1) as usize)] = av;
                c[(((i * 2) + 2) as usize)] = 200;
            }
        } else {
            unsafe {
                c[(((i * 2) + 1) as usize)] = 1000000;
                c[(((i * 2) + 2) as usize)] = 200;
            }
        }
    }
}
