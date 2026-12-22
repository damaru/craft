// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/struct-non-lval-1.c
// tags: portable c89
// c-note: Bug c/17855 comment dropped. The struct-f() prototype
// c-note: becomes an extern "C" fn; the non-lvalue f().z[baz]
// c-note: store is concretised through a temporary struct.
// c-note: The struct tag foo is renamed foo_s.
struct foo_s {
    x: c_char,
    y: c_char,
    z: [2]c_char
}
extern "C" {
    fn f() -> foo_s;
}
fn bar(baz: i32) -> void {
    var tmp: foo_s = f();
    tmp.z[baz as usize] = (1 as c_char);
}