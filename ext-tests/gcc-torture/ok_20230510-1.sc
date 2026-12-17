// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20230510-1.c
// tags: portable c99 needs-libc needs-cpp gcc-ext
// c-note: #define bool _Bool resolves to the SafeC bool type;
// c-note: __attribute__((noipa)) dropped and __builtin_abort becomes
// c-note: abort(); *a reads are in unsafe; bool <= is compared via
// c-note: i32 and *a | b is written *a || b;
// c-note: bool a = i becomes a = (i != 0).
extern "C" {
    fn abort() -> void;
}
fn f(a: ptr bool, b: bool) -> bool {
    var t: bool = false;
    unsafe {
        t = *a;
    }
    if ((t as i32) <= (b as i32)) {
        return b;
    }
    return t;
}
fn f1(a: ptr bool, b: bool) -> bool {
    unsafe {
        return (*a || b);
    }
}
fn main() -> i32 {
    for (var i2: i32 = 0; i2 <= 1; i2 += 1) {
        for (var j2: i32 = 0; j2 <= 1; j2 += 1) {
            var a: bool = i2 != 0;
            var bv: bool = j2 != 0;
            if ((f((&a) as ptr bool, bv) as i32) != (f1((&a) as ptr bool, bv) as i32)) {
                abort();
            }
        }
    }
    return 0;
}
