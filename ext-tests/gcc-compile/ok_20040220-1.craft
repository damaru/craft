// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20040220-1.c
// tags: portable c89 gcc-ext
// c-note: __attribute__((always_inline)) dropped; __builtin_expect(i, 0)
// c-note: rewritten as i != 0. irqs read inside unsafe (var global).
var irqs: i32 = 0;
fn kstat_irqs() -> i32 {
    var sum: i32 = 0;
    for (var i: i32 = 0; i < 1; i += 1) {
        if (i != 0) {
            unsafe {
                sum += irqs;
            }
        }
    }
    return sum;
}
fn show_interrupts() -> i32 {
    return kstat_irqs();
}
