// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/921123-2.c
// tags: portable c89 needs-libc
// c-note: Globals a/b are renamed ga/gb to avoid confusion with the
// c-note: fields; the shadowed file-scope x (main declares its own)
// c-note: is dropped. Global writes/reads are inside unsafe.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}

struct four_quarters { b0: c_ushort, b1: c_ushort, b2: c_ushort, b3: c_ushort }
var ga: i32 = 0;
var gb: i32 = 0;
fn f(j: four_quarters) -> void {
    unsafe { gb = j.b2 as i32; ga = j.b3 as i32; }
}
fn main() -> i32 {
    var x: four_quarters = four_quarters { b0: 0, b1: 0, b2: 0, b3: 0 };
    x.b0 = 0;
    x.b1 = 0;
    x.b2 = 0;
    x.b3 = 38;
    f(x);
    var aval: i32 = 0;
    unsafe { aval = ga; }
    if (aval != 38) { abort(); }
    exit(0);
    return 0;
}
