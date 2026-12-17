// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20040625-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the packed attribute is dropped (a single pointer field has
// c-note: no padding to remove, so layout is unchanged); noinline
// c-note: dropped; s->next becomes (*s).next inside unsafe.
struct s_t { next: ptr s_t }
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn maybe_next(var sv: ptr s_t, t: i32) -> ptr s_t {
    unsafe {
        if (t != 0) {
            sv = (*sv).next;
        }
    }
    return sv;
}
fn main() -> i32 {
    var s1: s_t = s_t { next: null };
    var s2: s_t = s_t { next: null };
    unsafe {
        s1.next = (&s2) as ptr s_t;
        if (maybe_next((&s1) as ptr s_t, 1) != ((&s2) as ptr s_t)) {
            abort();
        }
    }
    exit(0);
    return 0;
}
