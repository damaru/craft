// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/920202-1.c
// tags: portable c89 needs-libc
// c-note: var global accesses in f are in unsafe.
var rule_text_needs_stack_pop: i32 = 0;
var input_stack_pos: i32 = 1;
extern "C" {
    fn exit(status: c_int) -> void;
}
fn f() -> i32 {
    unsafe {
        rule_text_needs_stack_pop = 1;
        if (input_stack_pos <= 0) {
            return 1;
        } else {
            return 0;
        }
    }
}
fn main() -> i32 {
    f();
    exit(0);
    return 0;
}
