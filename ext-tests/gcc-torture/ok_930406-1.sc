// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/930406-1.c
// tags: portable c89 needs-libc needs-cpp gcc-ext
// c-note: #if defined(STACK_SIZE) resolved to the else branch
// c-note: (char big[0x1000]); the GNU statement expression with
// c-note: __label__ and goto is rewritten as a while (true) loop that
// c-note: breaks when x reaches 3, which is the same label exit.
extern "C" {
    fn exit(status: c_int) -> void;
}
fn f() -> void {
    var x: i32 = 1;
    var big: [4096]c_char = [0, ..];
    while (true) {
        x += 1;
        if (x == 3) {
            break;
        }
    }
    exit(0);
}
fn main() -> i32 {
    f();
    return 0;
}
