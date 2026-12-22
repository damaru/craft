// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/xorn.c
// tags: portable c89 needs-libc
// c-note: K&R parameters normalized to typed i32 fn parameters;
// c-note: the implicit-int main becomes fn main() -> i32 with an
// c-note: explicit return 0, and printf is declared via cinclude.
use io = cinclude("stdio.h");

fn xorn(a: i32, b: i32) -> i32 {
    return a ^ ~b;
}

fn not(a: i32) -> i32 {
    return ~a;
}

fn xor(a: i32, b: i32) -> i32 {
    return a ^ b;
}

fn main() -> i32 {
    for (var i: i32 = 0; i <= 1; i += 1) {
        for (var j: i32 = 0; j <= 1; j += 1) {
            io.printf("%d op %d = %d = %d?\n", i, j, 1 & xor(i, not(j)), 1 & xorn(i, j));
        }
    }
    return 0;
}
