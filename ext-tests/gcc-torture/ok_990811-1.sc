// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/990811-1.c
// tags: portable c89 needs-libc
// c-note: struct tag s and variable s collide in SafeC (E201), so the struct
// c-note: is s_s and the variable is sv; void* arguments are reinterpreted
// c-note: with unsafe casts; callers pass (&a[3]) as ptr void instead of
// c-note: array pointer arithmetic.
struct s_s { a: c_long, b: i32 }
extern "C" {
    fn abort() diverges;
    fn exit(status: c_int) -> void;
}
fn foo(x: i32, y: ptr void) -> i32 {
    match (x) {
        0 => {
            var p: ptr s_s = null;
            unsafe {
                p = y as ptr s_s;
                return ((*p).a) as i32;
            }
        }
        1 => {
            var p: ptr c_schar = null;
            unsafe {
                p = y as ptr c_schar;
                return (*p) as i32;
            }
        }
        2 => {
            var p: ptr c_short = null;
            unsafe {
                p = y as ptr c_short;
                return (*p) as i32;
            }
        }
        default => {
            abort();
        }
    }
    return 0;
}
fn main() -> i32 {
    var sv: s_s = s_s { a: 1, b: 2 };
    var sh: [10]c_short = [0, ..];
    var c: [10]c_schar = [0, ..];
    var vp: ptr void = null;
    for (var i: i32 = 0; i < 10; i += 1) {
        sh[i] = i as c_short;
        c[i] = i as c_schar;
    }
    unsafe {
        vp = (&sv) as ptr void;
    }
    if (foo(0, vp) != 1) {
        abort();
    }
    unsafe {
        vp = (&c[3]) as ptr void;
    }
    if (foo(1, vp) != 3) {
        abort();
    }
    unsafe {
        vp = (&sh[3]) as ptr void;
    }
    if (foo(2, vp) != 3) {
        abort();
    }
    exit(0);
    return 0;
}
