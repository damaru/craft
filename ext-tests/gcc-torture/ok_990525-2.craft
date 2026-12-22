// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/990525-2.c
// tags: portable c89 needs-libc
// c-note: typedef struct Test1 becomes a named struct; func1's C
// c-note: implicit-int return with no return statement is normalized
// c-note: to void; func2 is defined before func1; local test is
// c-note: renamed test_v (test is reserved).
struct Test1 {
    v: [4]i32,
}
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn func2() -> Test1 {
    var tmp: Test1 = Test1 { v: [0, 0, 0, 0] };
    tmp.v[0] = 10;
    tmp.v[1] = 20;
    tmp.v[2] = 30;
    tmp.v[3] = 40;
    return tmp;
}
fn func1() -> void {
    var test_v: Test1 = func2();
    if (test_v.v[0] != 10) {
        abort();
    }
    if (test_v.v[1] != 20) {
        abort();
    }
    if (test_v.v[2] != 30) {
        abort();
    }
    if (test_v.v[3] != 40) {
        abort();
    }
}
fn main() -> i32 {
    func1();
    exit(0);
    return 0;
}
