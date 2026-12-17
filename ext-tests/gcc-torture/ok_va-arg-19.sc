// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/va-arg-19.c
// tags: portable c89 needs-libc needs-cpp
// c-note: va_list/va_start/va_arg have no SafeC equivalent, so
// c-note: vafunction takes the nine trailing int arguments
// c-note: concretely (1 .. 9 from the sole call) and checks them in
// c-note: order; the empty dummy string becomes a c_char array.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn vafunction(dummy: ptr c_char, v0: i32, v1: i32, v2: i32, v3: i32, v4: i32, v5: i32, v6: i32, v7: i32, v8: i32) -> void {
    if (v0 != 1) {
        abort();
    }
    if (v1 != 2) {
        abort();
    }
    if (v2 != 3) {
        abort();
    }
    if (v3 != 4) {
        abort();
    }
    if (v4 != 5) {
        abort();
    }
    if (v5 != 6) {
        abort();
    }
    if (v6 != 7) {
        abort();
    }
    if (v7 != 8) {
        abort();
    }
    if (v8 != 9) {
        abort();
    }
    return;
}
fn main() -> i32 {
    var empty: [1]c_char = [0 as c_char];
    vafunction((&empty[0]) as ptr c_char, 1, 2, 3, 4, 5, 6, 7, 8, 9);
    exit(0);
    return 0;
}
