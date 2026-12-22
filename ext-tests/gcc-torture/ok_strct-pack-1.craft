// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/strct-pack-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the aligned(2)/packed attributes are dropped (no
// c-note: sizeof, layout or byte-alias observation in the test;
// c-note: only field stores and loads through a pointer, written
// c-note: (*t).field inside unsafe). TRIAL is renamed Trial_s.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
struct Trial_s { s: c_short, d: f64 }
fn checkq(t: ptr Trial_s) -> i32 {
    unsafe {
        if ((*t).s != (1 as c_short) || (*t).d != 16.0) {
            return 1;
        }
        return 0;
    }
}
fn main() -> i32 {
    var trial: Trial_s = Trial_s { s: 0, d: 0.0 };
    trial.s = 1;
    trial.d = 16.0;
    if (checkq((&trial) as ptr Trial_s) != 0) {
        abort();
    }
    exit(0);
    return 0;
}
