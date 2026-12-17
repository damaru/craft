// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/950628-1.c
// tags: portable c89 needs-libc
// c-note: typedef struct T becomes struct T628 with a type alias;
// c-note: char/short become c_char/c_short. C re-calls f() for each
// c-note: field test; f is pure, so the result is sequenced into r.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
struct T628 { hours: c_char, day: c_char, month: c_char, year: c_short }
type T = T628;
fn g() -> T {
    var now: T = T628 { hours: 0, day: 0, month: 0, year: 0 };
    now.hours = (1 as c_char);
    now.day = (2 as c_char);
    now.month = (3 as c_char);
    now.year = (4 as c_short);
    return now;
}
fn f() -> T {
    var virk: T = g();
    return virk;
}
fn main() -> i32 {
    var r: T = f();
    if (r.hours != (1 as c_char) || r.day != (2 as c_char) || r.month != (3 as c_char) || r.year != (4 as c_short)) {
        abort();
    }
    exit(0);
    return 0;
}
