// expect: E003 line 10 col 10
// expect: E003 line 11 col 11
// q: Q23 Q58
// ISS-216 (AC-11.y): a `ptr(const(T))` yields a read-only place, so writing
// `p[i] = e` or exclusively borrowing `^p[i]` is E003 even inside `unsafe`;
// reading it is accepted (ok_ptr_index_const_read).
fn f(p: ptr(const(i32))) -> i32 {
    var v: i32 = 0;
    unsafe {
        p[0] = 1;
        ^p[0];
        v = p[0];
    }
    return v;
}
