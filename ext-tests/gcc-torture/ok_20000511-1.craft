// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20000511-1.c
// tags: portable c89 needs-libc
// c-note: C assignment expressions used as call arguments are sequenced
// c-note: into assignment statements followed by the call; compound
// c-note: assignments become a = a op rhs; ternaries become if
// c-note: expressions; || and && produce bool and are cast to i32; the
// c-note: logical operators are explicit != 0 predicates.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn f(value: i32, expect: i32) -> void {
    if (value != expect) {
        abort();
    }
}
fn main() -> i32 {
    var a: i32 = 7;
    var b: i32 = 6;
    var c: i32 = 4;
    var d: i32 = 7;
    var e: i32 = 2;
    f(((a != 0) || ((b % c) != 0)) as i32, 1);
    f(if (a != 0) { b % c } else { 0 }, 2);
    a = b % c;
    f(a, 2);
    a = a * (b % c);
    f(a, 4);
    a = a / (b % c);
    f(a, 2);
    a = a % (b % c);
    f(a, 0);
    a = a + (b % c);
    f(a, 2);
    f(((d != 0) || ((c != 0) && (e != 0))) as i32, 1);
    f(if (d != 0) { ((c != 0) && (e != 0)) as i32 } else { 0 }, 1);
    d = ((c != 0) && (e != 0)) as i32;
    f(d, 1);
    d = d * (((c != 0) && (e != 0)) as i32);
    f(d, 1);
    d = d % (((c != 0) && (e != 0)) as i32);
    f(d, 0);
    d = d + (((c != 0) && (e != 0)) as i32);
    f(d, 1);
    d = d - (((c != 0) && (e != 0)) as i32);
    f(d, 0);
    f(((d != 0) || (c != 0) || (e != 0)) as i32, 1);
    f(if (d != 0) { ((c != 0) || (e != 0)) as i32 } else { 0 }, 0);
    d = ((c != 0) || (e != 0)) as i32;
    f(d, 1);
    d = d * (((c != 0) || (e != 0)) as i32);
    f(d, 1);
    d = d % (((c != 0) || (e != 0)) as i32);
    f(d, 0);
    d = d + (((c != 0) || (e != 0)) as i32);
    f(d, 1);
    d = d - (((c != 0) || (e != 0)) as i32);
    f(d, 0);
    exit(0);
    return 0;
}
