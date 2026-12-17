// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr49419.c
// tags: portable c89 needs-libc
// c-note: global t is renamed t_g; its writes and all t[x] indexing are
// c-note: inside unsafe. The second loop is sequenced so s[i] uses the
// c-note: pre-decrement i exactly as in C.
struct S_s { w: i32, x: i32, y: i32 }
var t_g: ptr S_s = null;
extern "C" {
    fn abort() -> void;
}
fn foo(n: i32, f: i32, s: ptr i32, m: i32) -> i32 {
    var x: i32 = 0;
    var i: i32 = 0;
    var a: i32 = 0;
    if (n == -1) {
        return 0;
    }
    unsafe {
        x = n;
        i = 0;
        while (t_g[x as usize].w == f && i < m) {
            x = t_g[x as usize].x;
            i = i + 1;
        }
    }
    if (i == m) {
        abort();
    }
    a = i + 1;
    unsafe {
        x = n;
        while (i > 0) {
            s[i as usize] = t_g[x as usize].y;
            x = t_g[x as usize].x;
            i = i - 1;
        }
        s[0 as usize] = x;
    }
    return a;
}
fn main() -> i32 {
    var s: [3]i32 = [0, ..];
    var buf: [3]S_s = [S_s { w: 1, x: 1, y: 2 }, S_s { w: 0, x: 0, y: 0 }, S_s { w: 0, x: 0, y: 0 }];
    unsafe {
        t_g = (&buf[0]) as ptr S_s;
    }
    if (foo(0, 1, (&s[0]) as ptr i32, 3) != 2) {
        abort();
    }
    if (s[0] != 1 || s[1] != 2) {
        abort();
    }
    return 0;
}
