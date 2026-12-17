// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/struct-non-lval-3.c
// tags: portable c89
// c-note: Bug c/17855 comment dropped. The assignment
// c-note: non-lvalue (p = q).z[baz] store concretises to
// c-note: p_g = q_g then p_g.z[baz] in unsafe. Tag foo
// c-note: renamed foo_s.
struct foo_s {
    x: c_char,
    y: c_char,
    z: [2]c_char
}
var p_g: foo_s = foo_s {};
var q_g: foo_s = foo_s {};
fn bar(baz: i32) -> void {
    unsafe {
        p_g = q_g;
        p_g.z[baz as usize] = (1 as c_char);
    }
}