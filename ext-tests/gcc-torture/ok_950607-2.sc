// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/950607-2.c
// tags: portable c89 needs-libc
// c-note: typedef struct Point is kept as struct Point with c_long
// c-note: fields; the (long long) casts become as c_longlong after
// c-note: each c_long subtraction.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
struct Point { p_x: c_long, p_y: c_long }
fn f(basePt: Point, pt1: Point, pt2: Point) -> i32 {
    var vector: c_longlong = (((pt1.p_x - basePt.p_x) as c_longlong) * ((pt2.p_y - basePt.p_y) as c_longlong)) - (((pt1.p_y - basePt.p_y) as c_longlong) * ((pt2.p_x - basePt.p_x) as c_longlong));
    if (vector > (0 as c_longlong)) {
        return 0;
    } else if (vector < (0 as c_longlong)) {
        return 1;
    }
    return 2;
}
fn main() -> i32 {
    var b: Point = Point { p_x: 0, p_y: 0 };
    var p1: Point = Point { p_x: 0, p_y: 0 };
    var p2: Point = Point { p_x: 0, p_y: 0 };
    b.p_x = (0 as c_long) - (23250 as c_long);
    b.p_y = (23250 as c_long);
    p1.p_x = (23250 as c_long);
    p1.p_y = (0 as c_long) - (23250 as c_long);
    p2.p_x = (0 as c_long) - (23250 as c_long);
    p2.p_y = (0 as c_long) - (23250 as c_long);
    var answer: i32 = f(b, p1, p2);
    if (answer != 1) {
        abort();
    }
    exit(0);
    return 0;
}
