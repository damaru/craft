// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr16808.c
// tags: portable c89 needs-libc
// c-note: The exp/f0/f prototypes become extern "C" fns. Field reads
// c-note: through Parser *p (p->x, p->s[0], p->s) are hoisted to temps
// c-note: inside unsafe for the loop/if tests; --p->x is sequenced;
// c-note: the char comparison p->s[0] <= 0 widens through i32.
struct Parser {
    x: i32,
    s: ptr c_char
}
extern "C" {
    fn exp(x: f64) -> f64;
    fn f0() -> void;
    fn f(x: f64) -> void;
}
fn pop(var p: ptr Parser) -> f64 {
    var ch: c_char = 0;
    unsafe {
        ch = (*p).s[0];
    }
    if ((ch as i32) <= 0) {
        f0();
        return 0.0;
    }
    unsafe {
        (*p).x = (*p).x - 1;
    }
    return 0.0;
}
fn evalFactor(var p: ptr Parser) -> void {
    while (true) {
        var xv: i32 = 0;
        unsafe {
            xv = (*p).x;
        }
        if (xv == 0) {
            break;
        }
        f(exp(pop(p)));
    }
}
fn evalTerm(var p: ptr Parser) -> void {
    while (true) {
        var ch: c_char = 0;
        unsafe {
            ch = (*p).s[0];
        }
        if (ch == (0 as c_char)) {
            break;
        }
        evalFactor(p);
    }
}
fn evalExpression(var p: ptr Parser) -> void {
    evalTerm(p);
    while (true) {
        var ch: c_char = 0;
        unsafe {
            ch = (*p).s[0];
        }
        if (ch == (0 as c_char)) {
            break;
        }
        evalTerm(p);
    }
}
fn evalPrimary(var p: ptr Parser) -> void {
    var has_s: bool = false;
    unsafe {
        has_s = (*p).s != null;
    }
    if (has_s) {
        return;
    }
    evalExpression(p);
}
