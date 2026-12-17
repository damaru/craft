// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/struct-non-lval-2.c
// tags: portable c89
// c-note: Bug c/17855 comment dropped. The conditional
// c-note: non-lvalue (r ? p : q).z[baz] store is concretised
// c-note: through a temporary struct selected from the var
// c-note: globals p_g/q_g in unsafe. Tag foo renamed foo_s.
struct foo_s {
    x: c_char,
    y: c_char,
    z: [2]c_char
}
var p_g: foo_s = foo_s {};
var q_g: foo_s = foo_s {};
var r_g: i32 = 0;
fn bar(baz: i32) -> void {
    var sel: foo_s = foo_s {};
    var rv: i32 = 0;
    unsafe {
        rv = r_g;
    }
    if (rv != 0) {
        unsafe {
            sel = p_g;
        }
    } else {
        unsafe {
            sel = q_g;
        }
    }
    sel.z[baz as usize] = (1 as c_char);
}