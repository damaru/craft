// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20061031-1.c
// tags: portable c89 gcc-ext
// c-note: __attribute__((noinline)) is dropped; the empty asm volatile("")
// c-note: statements have no SafeC equivalent and are dropped (they have
// c-note: no operands or effects); the loop variable is named sv.
const nunmap: [3]c_schar = [17 as c_schar, -1 as c_schar, 1 as c_schar];
fn ff(s: c_short) -> void {
}
fn f(delta: c_short) -> void {
    var p0: c_short = 2 as c_short;
    for (var sv: c_short = 0 as c_short; sv < (2 as c_short); sv += 1 as c_short) {
        p0 += delta;
        ff(sv);
        if (nunmap[p0 as i32] == (17 as c_schar)) {
        }
    }
}
fn main() -> i32 {
    f(-1 as c_short);
    return 0;
}
