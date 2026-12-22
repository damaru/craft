// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20020910-1.c
// tags: portable c89 needs-cpp
// c-note: the #if __INT_MAX__ test resolves to the #else branch and is
// c-note: dropped. The 20/12-bit fields become plain c_uint fields; the
// c-note: pointer-to-integer assignment goes through usize in unsafe.
struct XX {
    field1: c_uint,
    field2: c_uint,
}
var x0: c_uint = 0;
var yy: XX = XX { field1: 0, field2: 0 };
fn foo() -> void {
    var addr: usize = 0;
    unsafe {
        addr = ((&x0) as ptr c_uint) as usize;
        yy.field1 = addr as c_uint;
    }
}
