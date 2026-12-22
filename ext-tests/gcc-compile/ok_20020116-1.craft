// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20020116-1.c
// tags: portable c89 gcc-ext
// c-note: the noreturn attribute on noret is dropped; foo/noret are
// c-note: extern "C" declarations. a/b/d are var globals accessed in
// c-note: unsafe. switch becomes match on numeric codes (the C char
// c-note: cases 's'/'c'/'f'/'v'/'V'); the assignment in the while
// c-note: condition is sequenced. register is dropped.
var a: ptr c_char = null;
var b: ptr c_char = null;
var d: i32 = 0;
extern "C" {
    fn noret() -> void;
    fn foo(argc: i32, argv: ptr ptr c_char) -> i32;
}
fn main(argc: i32, argv: ptr ptr c_char) -> i32 {
    var c: i32 = 0;
    unsafe {
        d = 1;
    }
    while (true) {
        c = foo(argc, argv);
        if (c == -1) {
            break;
        }
        match (c) {
            115 | 99 | 102 => {
                unsafe {
                    a = b;
                }
            }
            118 => {
                unsafe {
                    d = 1;
                }
            }
            86 => {
                unsafe {
                    d = 0;
                }
            }
            default => { }
        }
    }
    noret();
    return 0;
}
