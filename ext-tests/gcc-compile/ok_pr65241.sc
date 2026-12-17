// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr65241.c
// tags: portable c89
// c-note: Enum members are qualified (E.C). The function-local static w[D]
// c-note: becomes a file-scope var array of 4. The dropped -fpermissive
// c-note: option has no check-mode effect. A return 0 is added on the
// c-note: fall-through path because fn1 returns i32.
enum E {
    A,
    B,
    C,
    D
}
extern "C" {
    fn fn4() -> void;
}
var w: [4]i32 = [0, ..];
fn fn1(p1: E) -> i32 {
    var hit: i32 = 0;
    unsafe {
        hit = w[p1 as usize];
    }
    if (hit != 0) {
        match (p1) {
            E.C => {
                unsafe {
                    w[p1 as usize] = 0;
                }
            }
            default => {
            }
        }
    }
    return 0;
}
fn fn2(p1: E) -> void {
    fn1(p1);
}
fn fn3(p1: E) -> void {
    fn2(p1);
    fn4();
    fn2(p1);
}
