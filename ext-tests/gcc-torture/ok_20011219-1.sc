// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20011219-1.c
// tags: portable c89 needs-libc
// c-note: switch becomes match on enum X with or-patterns; the default leaves
// c-note: a uninitialized in C and it is zero-initialized here for SafeC;
// c-note: string literal args use named str constants with raw_ptr.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
enum X { A, B, C, D, E, F, G, H, I, J, K, L, M, N, O, P, Q }

fn bar(x: ptr const c_char, y: i32, z: ptr const c_char) -> void {
}

fn foo(x: X, y: ptr const void) -> c_long {
    var a: c_long = 0;
    const foos: str = "foo";
    const bars: str = "bar";
    unsafe {
        match x {
            X.K | X.L | X.M | X.N | X.O => {
                a = *((y as ptr c_long));
            }
            default => {
                bar(raw_ptr(foos) as ptr const c_char, 1, raw_ptr(bars) as ptr const c_char);
            }
        }
    }
    return a;
}

fn main() -> i32 {
    var i: c_long = 24 as c_long;
    unsafe {
        if foo(X.N, ((&i) as ptr c_long) as ptr const void) != (24 as c_long) {
            abort();
        }
    }
    exit(0);
    return 0;
}
