// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/991229-2.c
// tags: portable c89
// c-note: the K&R void foo() declaration becomes an extern "C" fn;
// c-note: the double array reads are inside unsafe.
extern "C" {
    fn foo() -> void;
}
fn update(r: ptr f64) -> void {
    foo();
    {
        var y1: f64 = 0.0;
        unsafe {
            y1 = r[4] - r[11];
        }
    }
}
