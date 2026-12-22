// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/920710-1.c
// tags: portable c89 needs-libc
// c-note: ULLONG_MAX goes through a u64 local (E313 in c_ulong literals)
// c-note: and is converted to f64. The long/float comparison converts
// c-note: the long to f32, matching C usual arithmetic conversions.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}

fn main() -> i32 {
    var m: u64 = 18446744073709551615;
    var dm: f64 = m as f64;
    if (dm < 1.84467440737095e+19 || dm > 1.84467440737096e+19) { abort(); }
    var lv: c_long = 16777217;
    var lf: f32 = lv as f32;
    var gf: f32 = 16777217.0 as f32;
    if (lf != gf) { abort(); }
    exit(0);
    return 0;
}
