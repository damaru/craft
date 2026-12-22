// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20001121-1.c
// tags: portable c89
// c-note: the GNU statement expression in the bar() argument is sequenced
// c-note: into a var plus match before the call; the switch becomes match.
extern "C" {
    fn bar(x: c_int) -> c_int;
}
fn foo(x: i32) -> i32 {
    var y: i32 = 0;
    match x {
        0 => { y = 1; }
        1 => { y = 2; }
        2 => { y = 3; }
        3 => { y = 4; }
        4 => { y = 5; }
        5 => { y = 6; }
        default => { y = 7; }
    }
    return 1 + (bar(y as c_int) as i32);
}