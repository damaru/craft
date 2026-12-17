// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr33122.c
// tags: portable c89
// c-note: a string literal cannot initialise a ptr const field in an item
// c-note: initializer, so float_reg is a var global and its fields are set
// c-note: to raw_ptr(s_fadd) cast to ptr const c_char inside unsafe in foo
// c-note: before the element address is taken.
struct dis386 { x: ptr const c_char }
const s_fadd: str = "fadd";
var float_reg: [1][2]dis386 = [[dis386 { x: null }, dis386 { x: null }]];
fn foo(i: i32, j: i32) -> void {
    var dp: ptr dis386 = null;
    unsafe {
        float_reg[0 as usize][0 as usize].x = raw_ptr(s_fadd) as ptr const c_char;
        float_reg[0 as usize][1 as usize].x = raw_ptr(s_fadd) as ptr const c_char;
        dp = (&float_reg[(i - 1) as usize][j as usize]) as ptr dis386;
    }
}
