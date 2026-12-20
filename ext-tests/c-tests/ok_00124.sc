// source: refs/c-testsuite/tests/single-exec/00124.c
// tags: portable c89
// review: ok
// c-note: the C return 0 for a function pointer becomes null; a function
// type after ptr needs the extra parentheses; f2 is returned through an
// address cast because C lets a function name decay; the call through p
// keeps the C spelling (*p)(...)
fn f2(c: i32, b: i32) -> i32 {
    return c - b;
}
fn f1(a: i32, b: i32) -> ptr ((i32, i32) -> i32) { unsafe {
    if (a != b) {
        return (&f2) as ptr ((i32, i32) -> i32);
    }
    return null;
} }
fn main() -> i32 { unsafe {
    var p: ptr ((i32, i32) -> ptr ((i32, i32) -> i32)) = null;
    p = (&f1) as ptr ((i32, i32) -> ptr ((i32, i32) -> i32));
    return (*(*p)(0, 2))(2, 2);
} }