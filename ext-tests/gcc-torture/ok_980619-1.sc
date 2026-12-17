// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/ieee/980619-1.c
// tags: portable c89 needs-libc
// c-note: the for(;;i++) loop becomes a while(true) loop with the
// c-note: increment sequenced at the end of the body (break skips it,
// c-note: as in C); sizeof(float) is spelled sizeof(f32).
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn main() -> i32 {
    var reale: f32 = 1.0;
    var oneplus: f32 = 0.0;
    var i: i32 = 0;
    if (sizeof(f32) != (4 as usize)) {
        exit(0);
    }
    while (true) {
        oneplus = 1.0 + reale;
        if (oneplus == 1.0) {
            break;
        }
        reale = reale / 2.0;
        i += 1;
    }
    if (i != 24) {
        abort();
    } else {
        exit(0);
    }
    return 0;
}
