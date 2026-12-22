// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20000105-2.c
// tags: portable c89 gcc-ext
// c-note: (int) "" casts a string literal to int; spelled via a named str
// c-note: const, raw_ptr to ptr c_char, then casts to i32 and c_longlong,
// c-note: all inside unsafe.
const empty_str: str = "";
fn foo() -> void {
    var i: c_longlong = 0;
    unsafe {
        i = ((raw_ptr(empty_str) as ptr c_char) as i32) as c_longlong;
    }
}
