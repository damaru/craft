// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr27073.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the __attribute__((noinline)) annotation is dropped.
// c-note: while (n--) with *p++ stores is sequenced into a countdown
// c-note: loop storing through a local pointer copy in unsafe.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn foo(p: ptr i32, d1: i32, d2: i32, d3: i32, count: c_short, s1: i32, s2: i32, s3: i32, s4: i32, s5: i32) -> void {
    var pp: ptr i32 = p;
    var n: i32 = count as i32;
    while (n != 0) {
        n -= 1;
        unsafe {
            *pp = s1;
            pp = pp + 1;
            *pp = s2;
            pp = pp + 1;
            *pp = s3;
            pp = pp + 1;
            *pp = s4;
            pp = pp + 1;
            *pp = s5;
            pp = pp + 1;
        }
    }
}
fn main() -> i32 {
    var x: [10]i32 = [0, ..];
    foo((&x[0]) as ptr i32, 0, 0, 0, 2, 100, 200, 300, 400, 500);
    for (var i: i32 = 0; i < 10; i += 1) {
        if (x[i as usize] != ((i % 5 + 1) * 100)) {
            abort();
        }
    }
    exit(0);
    return 0;
}
