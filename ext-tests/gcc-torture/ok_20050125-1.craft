// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20050125-1.c
// tags: portable c89 needs-libc
// c-note: struct tag parse becomes Parse. The condition's *p->next++
// c-note: is sequenced explicitly and the || short-circuit preserved:
// c-note: seterr runs only when the bracket test fails. The fake
// c-note: (char *)0x12345 pointer is built inside unsafe; field reads
// c-note: and writes through p are inside unsafe.
extern "C" {
    fn abort() -> void;
}
struct Parse { next: ptr c_char, end: ptr c_char, error: i32 }
fn seterr(p: ptr Parse, err: i32) -> i32 {
    unsafe {
        (*p).error = err;
    }
    return 0;
}
fn bracket_empty(p: ptr Parse) -> void {
    unsafe {
        var matched: bool = false;
        var before_end: bool = (*p).next < (*p).end;
        if (before_end) {
            var ch: c_char = *(*p).next;
            (*p).next = (*p).next + 1;
            if (ch == (']' as c_char)) {
                matched = true;
            }
        }
        if (!matched) {
            var _r: i32 = seterr(p, 7);
        }
    }
}
fn main() -> i32 {
    var p: Parse = Parse { next: null, end: null, error: 0 };
    unsafe {
        var fake: ptr c_char = (0x12345 as usize) as ptr c_char;
        p.next = fake;
        p.end = fake;
    }
    p.error = 0;
    bracket_empty((&p) as ptr Parse);
    if (p.error != 7) {
        abort();
    }
    return 0;
}
