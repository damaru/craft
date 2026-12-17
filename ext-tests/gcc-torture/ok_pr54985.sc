// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr54985.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __attribute__((noinline, noclone)) is dropped. while
// c-note: (count--) is sequenced as test-then-decrement at the top of
// c-note: the body (the final -1 value is never observed). item++ is
// c-note: pointer arithmetic inside unsafe.
struct ST_s { a: i32 }
extern "C" {
    fn abort() -> void;
}
fn foo(s: ptr ST_s, c: i32) -> i32 {
    var first: i32 = 1;
    var count: i32 = c;
    var item: ptr ST_s = s;
    var a: i32 = 0;
    var x: i32 = 0;
    unsafe {
        a = (*s).a;
    }
    while (count != 0) {
        count = count - 1;
        unsafe {
            x = (*item).a;
        }
        if (first != 0) {
            first = 0;
        } else if (x >= a) {
            return 1;
        }
        a = x;
        unsafe {
            item = item + 1;
        }
    }
    return 0;
}
fn main() -> i32 {
    var arr1: [2]ST_s = [ST_s { a: 2 }, ST_s { a: 1 }];
    if (foo((&arr1[0]) as ptr ST_s, 2) != 0) {
        abort();
    }
    return 0;
}
