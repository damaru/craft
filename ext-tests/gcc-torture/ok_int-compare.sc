// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/int-compare.c
// tags: portable c89 needs-libc needs-cpp
// c-note: The K&R/implicit-int definitions are normalized to typed SafeC
// c-note: signatures returning i32 0/1. The fns named true/false are renamed
// c-note: truef/falsef (true/false are keywords). INT_MAX/INT_MIN from
// c-note: limits.h become consts.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
const INT_MAX: i32 = 2147483647;
const INT_MIN: i32 = -2147483647 - 1;
fn gt(a: i32, b: i32) -> i32 {
    if (a > b) {
        return 1;
    }
    return 0;
}
fn ge(a: i32, b: i32) -> i32 {
    if (a >= b) {
        return 1;
    }
    return 0;
}
fn lt(a: i32, b: i32) -> i32 {
    if (a < b) {
        return 1;
    }
    return 0;
}
fn le(a: i32, b: i32) -> i32 {
    if (a <= b) {
        return 1;
    }
    return 0;
}
fn truef(c: i32) -> void {
    if (c == 0) {
        abort();
    }
}
fn falsef(c: i32) -> void {
    if (c != 0) {
        abort();
    }
}
fn f() -> void {
        truef(gt(2, 1));
        falsef(gt(1, 2));
        truef(gt(INT_MAX, 0));
        falsef(gt(0, INT_MAX));
        truef(gt(INT_MAX, 1));
        falsef(gt(1, INT_MAX));
        falsef(gt(INT_MIN, 0));
        truef(gt(0, INT_MIN));
        falsef(gt(INT_MIN, 1));
        truef(gt(1, INT_MIN));
        truef(gt(INT_MAX, INT_MIN));
        falsef(gt(INT_MIN, INT_MAX));
        truef(ge(2, 1));
        falsef(ge(1, 2));
        truef(ge(INT_MAX, 0));
        falsef(ge(0, INT_MAX));
        truef(ge(INT_MAX, 1));
        falsef(ge(1, INT_MAX));
        falsef(ge(INT_MIN, 0));
        truef(ge(0, INT_MIN));
        falsef(ge(INT_MIN, 1));
        truef(ge(1, INT_MIN));
        truef(ge(INT_MAX, INT_MIN));
        falsef(ge(INT_MIN, INT_MAX));
        falsef(lt(2, 1));
        truef(lt(1, 2));
        falsef(lt(INT_MAX, 0));
        truef(lt(0, INT_MAX));
        falsef(lt(INT_MAX, 1));
        truef(lt(1, INT_MAX));
        truef(lt(INT_MIN, 0));
        falsef(lt(0, INT_MIN));
        truef(lt(INT_MIN, 1));
        falsef(lt(1, INT_MIN));
        falsef(lt(INT_MAX, INT_MIN));
        truef(lt(INT_MIN, INT_MAX));
        falsef(le(2, 1));
        truef(le(1, 2));
        falsef(le(INT_MAX, 0));
        truef(le(0, INT_MAX));
        falsef(le(INT_MAX, 1));
        truef(le(1, INT_MAX));
        truef(le(INT_MIN, 0));
        falsef(le(0, INT_MIN));
        truef(le(INT_MIN, 1));
        falsef(le(1, INT_MIN));
        falsef(le(INT_MAX, INT_MIN));
        truef(le(INT_MIN, INT_MAX));
}
fn main() -> i32 {
    f();
    exit(0);
    return 0;
}
