// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20010209-1.c
// tags: portable c89 needs-libc
// c-note: the C VLA int x[b] becomes a fixed [6]i32 array because main sets
// c-note: the global b to 6 before calling foo; the nested function bar is
// c-note: lifted to a top-level fn taking the base pointer, with a local
// c-note: pointer for indexing since assignment through a ptr parameter is
// c-note: not allowed.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
var b: i32 = 0;

fn bar(t: ptr i32, n: i32) -> i32 {
    var q: ptr i32 = t;
    var i: i32 = 0;
    unsafe {
        while i < n {
            var prev: i32 = 0;
            if i > 0 {
                prev = q[(i - 1) as usize];
            }
            q[i as usize] = i + prev;
            i += 1;
        }
        return q[(n - 1) as usize];
    }
}

fn foo() -> i32 {
    var x: [6]i32 = [0, ..];
    unsafe {
        return bar((&x[0]) as ptr i32, b);
    }
}

fn main() -> i32 {
    unsafe {
        b = 6;
    }
    if foo() != 15 {
        abort();
    }
    exit(0);
    return 0;
}
