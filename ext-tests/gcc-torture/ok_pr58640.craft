// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr58640.c
// tags: portable c89 needs-libc
// c-note: exit is declared in an extern "C" block returning void
// c-note: (with an unreachable return 0 after it in main). The
// c-note: signed char result type is c_schar. var global accesses
// c-note: are in unsafe.
extern "C" {
    fn exit(status: c_int) -> void;
}
var a: i32 = 0;
var b: i32 = 0;
var c: i32 = 0;
var d: i32 = 1;
var e: i32 = 0;
fn foo() -> c_schar {
    unsafe {
        var ff: i32 = 1;
        var gg: i32 = a;
        while (ff < 3) {
            while (b < 1) {
                if (d != 0) {
                    c = 0;
                    while (c < 4) {
                        ff = 0;
                        while (ff < 3) {
                            e = 0;
                            while (e < 1) {
                                a = gg;
                                e += 1;
                            }
                            if (ff != 0) {
                                break;
                            }
                            ff += 1;
                        }
                        c += 1;
                    }
                } else if (ff != 0) {
                    continue;
                }
                return (0 as c_schar);
            }
            ff += 1;
        }
        return (0 as c_schar);
    }
}
fn main() -> i32 {
    foo();
    exit(0);
    return 0;
}
