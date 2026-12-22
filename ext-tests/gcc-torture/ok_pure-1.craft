// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pure-1.c
// tags: portable c89 needs-cpp gcc-ext
// c-note: the __pure__/__const__ attributes on func0/func1 are dropped
// c-note: (they only license optimizer elimination, which check mode
// c-note: does not perform) and func0/func1 are defined directly with
// c-note: no forward declarations. The local array i is renamed i_arr
// c-note: (it shadows the global in C); the global i becomes i_g and
// c-note: its reads are in unsafe. The #ifndef __OPTIMIZE__ stubs for
// c-note: link_error* are omitted: the optimizing configuration keeps
// c-note: them as extern declarations.
var i_g: i32 = 2;
extern "C" {
    fn link_error0() -> void;
    fn link_error1() -> void;
    fn link_error2() -> void;
    fn link_error3() -> void;
    fn link_error4() -> void;
    fn link_error5() -> void;
    fn link_error6() -> void;
    fn link_error7() -> void;
}
fn func0(a: i32) -> i32 {
    unsafe {
        return a - i_g;
    }
}
fn func1(a: i32) -> i32 {
    return a - a;
}
fn func2(a: i32) -> i32 {
    unsafe {
        return i_g + a;
    }
}
fn func3(a: i32) -> i32 {
    return a * 3;
}
fn func4(a: i32) -> i32 {
    return func0(a) + a;
}
fn func5(a: i32) -> i32 {
    return a + func1(a);
}
fn func6(a: i32) -> i32 {
    return func2(a) + a;
}
fn func7(a: i32) -> i32 {
    return func3(a) + a;
}
fn main() -> i32 {
    var i_arr: [10]i32 = [0, ..];
    var r: i32 = 0;
    i_arr[0] = 0;
    r = func0(0);
    if (i_arr[0] != 0) {
        link_error0();
    }
    i_arr[1] = 0;
    r = func1(0);
    if (i_arr[1] != 0) {
        link_error1();
    }
    i_arr[2] = 0;
    r = func2(0);
    if (i_arr[2] != 0) {
        link_error2();
    }
    i_arr[3] = 0;
    r = func3(0);
    if (i_arr[3] != 0) {
        link_error3();
    }
    i_arr[4] = 0;
    r = func4(0);
    if (i_arr[4] != 0) {
        link_error4();
    }
    i_arr[5] = 0;
    r = func5(0);
    if (i_arr[5] != 0) {
        link_error5();
    }
    i_arr[6] = 0;
    r = func6(0);
    if (i_arr[6] != 0) {
        link_error6();
    }
    i_arr[7] = 0;
    r = func7(0);
    if (i_arr[7] != 0) {
        link_error7();
    }
    return r;
}
