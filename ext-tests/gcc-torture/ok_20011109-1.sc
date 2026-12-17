// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20011109-1.c
// tags: portable c89 needs-libc
// c-note: each switch becomes a match on x with shared case labels using
// c-note: or-patterns and break becoming the end of the arm.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn fail1() -> void { abort(); }
fn fail2() -> void { abort(); }
fn fail3() -> void { abort(); }
fn fail4() -> void { abort(); }

fn foo(x: c_long) -> void {
    match x {
        -6 => { fail1(); }
        0 => { fail2(); }
        1 | 2 => { }
        3 | 4 | 5 => { fail3(); }
        default => { fail4(); }
    }
    match x {
        -3 => { fail1(); }
        0 | 4 => { fail2(); }
        1 | 3 => { }
        2 | 8 => { abort(); }
        default => { fail4(); }
    }
}

fn main() -> i32 {
    foo(1 as c_long);
    exit(0);
    return 0;
}
