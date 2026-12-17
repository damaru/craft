// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20040302-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: computed goto through a label-address table has no SafeC form,
// c-note: so bar is a loop matching on *pc (0 = lab0 step, 1 = end);
// c-note: volatile is dropped and 0xffffffff is built as -1; the goto
// c-note: target requirement (label_values) is noted here; pc is a
// c-note: var parameter because the loop steps it.
const code: [5]i32 = [0, 0, 0, 0, 1];
fn foo(x: i32) -> void {
    var b: i32 = (0 - 1);
}
fn bar(var pc: ptr i32) -> void {
    unsafe {
        while (true) {
            match (*pc) {
                0 => {
                    foo(0);
                    pc = pc + 1;
                }
                default => {
                    return;
                }
            }
        }
    }
}
fn main() -> i32 {
    bar((&code[0]) as ptr i32);
    return 0;
}
