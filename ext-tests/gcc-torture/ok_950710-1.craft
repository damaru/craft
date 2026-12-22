// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/950710-1.c
// tags: portable c89 needs-libc
// c-note: Struct tags twelve/pair become twelve_s/pair_s. g returns an
// c-note: uninitialised pair in C; it is zero-initialised here (the
// c-note: value is never observed). The (char *)&b - (char *)&a
// c-note: difference is computed via usize casts inside unsafe
// c-note: (pointer subtraction is not defined, E300). sizeof(a)
// c-note: becomes sizeof(twelve_s).
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
struct twelve_s { a: i32, b: i32, c: i32 }
struct pair_s { first: i32, second: i32 }
fn g() -> pair_s {
    var p: pair_s = pair_s { first: 0, second: 0 };
    return p;
}
fn f() -> void {
    for (var i: i32 = 0; i < 1; i += 1) {
        for (var j: i32 = 0; j < 1; j += 1) {
            if (1 == 0) {
                for (var k: i32 = 0; k < 1; k += 1) {
                    var _e: pair_s = g();
                }
            } else {
                var a: twelve_s = twelve_s { a: 0, b: 0, c: 0 };
                var b: twelve_s = twelve_s { a: 0, b: 0, c: 0 };
                unsafe {
                    var pa: ptr c_char = (&a) as ptr c_char;
                    var pb: ptr c_char = (&b) as ptr c_char;
                    var diff: isize = ((pb as usize) as isize) - ((pa as usize) as isize);
                    var adiff: isize = if (diff < (0 as isize)) { (0 as isize) - diff } else { diff };
                    if ((adiff as usize) < sizeof(twelve_s)) {
                        abort();
                    }
                }
            }
        }
    }
}
fn main() -> i32 {
    f();
    exit(0);
    return 0;
}
