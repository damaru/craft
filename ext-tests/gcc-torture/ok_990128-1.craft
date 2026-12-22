// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/990128-1.c
// tags: portable c89 needs-libc needs-cpp
// c-note: #define MAX becomes a usize const; the unused printf
// c-note: declaration is dropped; field accesses through ptr s, taking
// c-note: addresses of globals, the global count, and *pp are in
// c-note: unsafe; look/sub are defined before main; the parameters p
// c-note: and pp that sub/look assign through are var parameters.
struct s {
    n: ptr s,
}
const MAX: usize = 10;
var p: ptr s = null;
var ss: s = s { n: null };
var sss: [MAX]s = [s { n: null }, ..];
var count: i32 = 0;
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn look(p: ptr s, var pp: ptr ptr s) -> i32 {
    var q: ptr s = p;
    while (q != null) {
        unsafe {
            q = (*q).n;
        }
    }
    unsafe {
        *pp = q;
        count += 1;
    }
    return 1;
}
fn sub(var p: ptr s, pp: ptr ptr s) -> void {
    while (look(p, pp) != 0) {
        if (p != null) {
            unsafe {
                p = (*p).n;
            }
        } else {
            break;
        }
    }
}
fn main() -> i32 {
    var pp: ptr s = null;
    var next: ptr s = null;
    var i: i32 = 0;
    var cnt: i32 = 0;
    unsafe {
        p = (&ss) as ptr s;
        next = p;
        for (i = 0; i < (MAX as i32); i += 1) {
            (*next).n = (&sss[i]) as ptr s;
            next = (*next).n;
        }
        (*next).n = null;
        sub(p, (&pp) as ptr ptr s);
        cnt = count;
    }
    if (cnt != (MAX as i32) + 2) {
        abort();
    }
    exit(0);
    return 0;
}
