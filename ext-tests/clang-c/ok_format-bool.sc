// source: refs/rust/src/llvm-project/clang/test/Sema/format-bool.c
// tags: sema format-bool
// review: fixed E401: the read-only global `b` became `const`
// c-note: Upstream runs in C and C++ (BOOL=_Bool/bool) and expects -verify
// warnings: %c/%lc with a boolean argument, %f/%ld/%lld with a bool, and
// (under -Wformat-type-confusion) %hd/%hu with a bool. SafeC has no format
// attribute (printf is the real glibc declaration via the C99 prelude) and
// bool locals/parameters do not lower, so BOOL b becomes an i32 0/1 global
// (bool global would work only as a predicate; i32 keeps the value usable
// as an int argument) and the calls are kept verbatim with i32 arguments:
// %d/%hd/%hhd/%u/%hu/%hhu/%c/%lc with b, %c with (1==1) as i32 1, and
// %f/%ld/%lld now receive b as i32 (promoted by the C varargs rules at
// runtime, exactly the mismatch upstream warns about). The upstream
// warnings cannot be expressed (no SafeC format checking). The __OBJC__
// branch (NSString stringWithFormat: with YES/NO) has no SafeC equivalent
// and is dropped. main keeps the C body; C main has no return, return 0
// added.
use io = cinclude("stdio.h");

const b: i32 = 0;

fn main() -> i32 { unsafe {
    io.printf("%d", b);
    io.printf("%hd", b);
    io.printf("%hhd", b);
    io.printf("%u", b);
    io.printf("%hu", b);
    io.printf("%hhu", b);
    io.printf("%c", b);
    io.printf("%lc", b);
    io.printf("%c", 1);
    io.printf("%f", b);
    io.printf("%ld", b);
    io.printf("%lld", b);
    return 0;
} }
