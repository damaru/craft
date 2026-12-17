// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20000105-1.c
// tags: portable c89 gcc-ext
// c-note: the dead help: label and its __builtin_exit(0) before the first
// c-note: case are dropped (unreachable in the switch). argv[1][0] is read
// c-note: into an i32 and matched on numeric codes, because char-literal
// c-note: patterns do not unify with c_char (E300/E303).
fn main(na: i32, argv: ptr ptr c_char) -> i32 {
    var wflg: i32 = 0;
    var tflg: i32 = 0;
    var dflg: i32 = 0;
    var ch: i32 = 0;
    while (true) {
        unsafe {
            ch = **(argv + 1) as i32;
        }
        match (ch) {
            119 => { wflg = 1; }
            87 => { wflg = 1; }
            116 => { tflg = 1; }
            84 => { tflg = 1; }
            100 => { dflg = 1; }
            default => { }
        }
    }
    return 0;
}
