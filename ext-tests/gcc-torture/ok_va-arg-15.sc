// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/va-arg-15.c
// tags: portable c89 needs-libc needs-cpp
// c-note: va_list/va_start/va_arg have no SafeC equivalent, so
// c-note: vafunction takes the eighteen trailing arguments
// c-note: concretely (odd positions i32, even positions f64, from the
// c-note: sole call in main) and checks each in order; the flag
// c-note: alternation loop becomes the explicit checks. The empty
// c-note: dummy string becomes a c_char array.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn vafunction(dummy: ptr c_char, p1: i32, p2: f64, p3: i32, p4: f64, p5: i32, p6: f64, p7: i32, p8: f64, p9: i32, p10: f64, p11: i32, p12: f64, p13: i32, p14: f64, p15: i32, p16: f64, p17: i32, p18: f64) -> void {
    if (p1 != 1) {
        abort();
    }
    if (p2 != 2.0) {
        abort();
    }
    if (p3 != 3) {
        abort();
    }
    if (p4 != 4.0) {
        abort();
    }
    if (p5 != 5) {
        abort();
    }
    if (p6 != 6.0) {
        abort();
    }
    if (p7 != 7) {
        abort();
    }
    if (p8 != 8.0) {
        abort();
    }
    if (p9 != 9) {
        abort();
    }
    if (p10 != 10.0) {
        abort();
    }
    if (p11 != 11) {
        abort();
    }
    if (p12 != 12.0) {
        abort();
    }
    if (p13 != 13) {
        abort();
    }
    if (p14 != 14.0) {
        abort();
    }
    if (p15 != 15) {
        abort();
    }
    if (p16 != 16.0) {
        abort();
    }
    if (p17 != 17) {
        abort();
    }
    if (p18 != 18.0) {
        abort();
    }
    return;
}
fn main() -> i32 {
    var empty: [1]c_char = [0 as c_char];
    vafunction((&empty[0]) as ptr c_char, 1, 2.0, 3, 4.0, 5, 6.0, 7, 8.0, 9, 10.0, 11, 12.0, 13, 14.0, 15, 16.0, 17, 18.0);
    exit(0);
    return 0;
}
