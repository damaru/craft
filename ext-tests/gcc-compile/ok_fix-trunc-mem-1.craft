// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/fix-trunc-mem-1.c
// tags: portable c89
// c-note: The implicit float-to-integer conversions on storing
// c-note: through ptr are explicit as casts inside unsafe.

fn f1(v: f32, p: ptr i32) -> void {
    unsafe {
        *p = v as i32;
    }
}
fn f2(v: f32, p: ptr c_uint) -> void {
    unsafe {
        *p = v as c_uint;
    }
}
fn f3(v: f32, p: ptr c_longlong) -> void {
    unsafe {
        *p = v as c_longlong;
    }
}
fn f4(v: f32, p: ptr c_ulonglong) -> void {
    unsafe {
        *p = v as c_ulonglong;
    }
}
fn f5(v: f64, p: ptr i32) -> void {
    unsafe {
        *p = v as i32;
    }
}
fn f6(v: f64, p: ptr c_uint) -> void {
    unsafe {
        *p = v as c_uint;
    }
}
fn f7(v: f64, p: ptr c_longlong) -> void {
    unsafe {
        *p = v as c_longlong;
    }
}
fn f8(v: f64, p: ptr c_ulonglong) -> void {
    unsafe {
        *p = v as c_ulonglong;
    }
}
