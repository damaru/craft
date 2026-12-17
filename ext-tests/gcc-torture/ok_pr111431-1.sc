// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr111431-1.c
// tags: portable c89 needs-libc needs-cpp gcc-ext
// c-note: the token-pasting macros are concretized to the six functions
// c-note: for constants 0/1/5 in plain and volatile form (volatile dropped,
// c-note: bodies identical); the _Bool local/return become bool/i32 via an
// c-note: explicit as i32 conversion; noipa dropped.
extern "C" {
    fn abort() -> void;
}
fn func_0_(a: i32) -> i32 {
    var b: bool = a == 0;
    return a & (b as i32);
}
fn func_0_volatile(a: i32) -> i32 {
    var b: bool = a == 0;
    return a & (b as i32);
}
fn func_1_(a: i32) -> i32 {
    var b: bool = a == 1;
    return a & (b as i32);
}
fn func_1_volatile(a: i32) -> i32 {
    var b: bool = a == 1;
    return a & (b as i32);
}
fn func_5_(a: i32) -> i32 {
    var b: bool = a == 5;
    return a & (b as i32);
}
fn func_5_volatile(a: i32) -> i32 {
    var b: bool = a == 5;
    return a & (b as i32);
}
fn main() -> i32 {
    for (var av: i32 = 0 - 10; av <= 10; av += 1) {
        if (func_0_(av) != func_0_volatile(av)) {
            abort();
        }
        if (func_1_(av) != func_1_volatile(av)) {
            abort();
        }
        if (func_5_(av) != func_5_volatile(av)) {
            abort();
        }
    }
    return 0;
}
