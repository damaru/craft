// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/930408-1.c
// tags: portable c89 needs-libc
// c-note: the field named eval is renamed eval_ (eval is reserved);
// c-note: the anonymous struct is named EvalStruct and enum members are
// c-note: qualified (Foo.e0/Foo.e1); accesses to the var global s_val
// c-note: are inside unsafe; the switch becomes a match.
enum Foo { e0, e1 }
struct EvalStruct { eval_: Foo }
var s_val: EvalStruct = EvalStruct { eval_: Foo.e0 };
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn p() -> void {
    abort();
}
fn f() -> void {
    unsafe {
        match (s_val.eval_) {
            Foo.e0 => { p(); }
            default => {}
        }
    }
}
fn main() -> i32 {
    unsafe {
        s_val.eval_ = Foo.e1;
        f();
    }
    exit(0);
    return 0;
}
