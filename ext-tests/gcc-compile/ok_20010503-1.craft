// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20010503-1.c
// tags: portable c89
// c-note: the parameter named type is renamed type_v (reserved word);
// c-note: f1/f2 prototypes become extern "C" declarations.
extern "C" {
    fn f1(x: f64) -> void;
    fn f2(x: i32) -> void;
}
fn foo(type_v: i32, xx: f64) -> void {
    if (type_v != 0) {
        f1(xx);
    } else {
        f2(type_v);
    }
}
fn bar(type_v: i32) -> void {
    foo(type_v, 1.0);
}