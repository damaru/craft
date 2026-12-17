// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr98849.c
// tags: portable c89
var a: [1024]c_uint = [0, ..];
var b: [1024]c_uint = [0, ..];
var c: [1024]i32 = [0, ..];
var d: [1024]i32 = [0, ..];
fn f1() -> void {
    for (var i: i32 = 0; i < 1024; i += 1) {
        unsafe {
            a[i as usize] = b[i as usize] << (3 as c_uint);
        }
    }
}
fn f2(x: i32) -> void {
    for (var i: i32 = 0; i < 1024; i += 1) {
        unsafe {
            a[i as usize] = b[i as usize] << (x as c_uint);
        }
    }
}
fn f3() -> void {
    for (var i: i32 = 0; i < 1024; i += 1) {
        unsafe {
            c[i as usize] = d[i as usize] << 3;
        }
    }
}
fn f4(x: i32) -> void {
    for (var i: i32 = 0; i < 1024; i += 1) {
        unsafe {
            c[i as usize] = d[i as usize] << x;
        }
    }
}
fn f5() -> void {
    for (var i: i32 = 0; i < 1024; i += 1) {
        unsafe {
            a[i as usize] = b[i as usize] >> (3 as c_uint);
        }
    }
}
fn f6(x: i32) -> void {
    for (var i: i32 = 0; i < 1024; i += 1) {
        unsafe {
            a[i as usize] = b[i as usize] >> (x as c_uint);
        }
    }
}
fn f7() -> void {
    for (var i: i32 = 0; i < 1024; i += 1) {
        unsafe {
            c[i as usize] = d[i as usize] >> 3;
        }
    }
}
fn f8(x: i32) -> void {
    for (var i: i32 = 0; i < 1024; i += 1) {
        unsafe {
            c[i as usize] = d[i as usize] >> x;
        }
    }
}
