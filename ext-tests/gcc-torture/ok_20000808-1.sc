// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20000808-1.c
// tags: portable c89 needs-libc
// c-note: K&R Point value params are typed fn params; long maps to c_long.
extern "C" {
    fn abort() -> void;
    fn exit(code: i32) -> void;
}
struct Point {
    p_x: c_long,
    p_y: c_long,
}
fn bar() -> void {
}
fn f(p0: Point, p1: Point, p2: Point, p3: Point, p4: Point, p5: Point) -> void {
    if (p0.p_x != 0 || p0.p_y != 1
        || p1.p_x != -1 || p1.p_y != 0
        || p2.p_x != 1 || p2.p_y != -1
        || p3.p_x != -1 || p3.p_y != 1
        || p4.p_x != 0 || p4.p_y != -1
        || p5.p_x != 1 || p5.p_y != 0) {
        abort();
    }
}
fn foo() -> void {
    var p0: Point = Point { p_x: 0, p_y: 1 };
    var p1: Point = Point { p_x: -1, p_y: 0 };
    var p2: Point = Point { p_x: 1, p_y: -1 };
    var p3: Point = Point { p_x: -1, p_y: 1 };
    var p4: Point = Point { p_x: 0, p_y: -1 };
    var p5: Point = Point { p_x: 1, p_y: 0 };
    bar();
    f(p0, p1, p2, p3, p4, p5);
}
fn main() -> i32 {
    foo();
    exit(0);
    return 0;
}
