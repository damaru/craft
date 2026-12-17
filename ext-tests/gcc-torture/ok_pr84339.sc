// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr84339.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __attribute__((noipa)) dropped; the flexible array member is
// c-note: concretised to 17 c_char (1 + the 16 slack bytes of the C
// c-note: malloc size, sizeof(struct S) + 16 = 20 with padding;
// c-note: the allocation is 24 bytes, the SafeC sizeof the
// c-note: concretised struct);
// c-note: __builtin_malloc/strcpy/strlen become plain extern calls and
// c-note: __builtin_free is dropped (no free spelling: an extern block
// c-note: declaration collides with the prelude name); field accesses
// c-note: through the pointer are in unsafe via (*p).field.
struct S { a: i32, b: [17]c_char }
extern "C" {
    fn abort() -> void;
    fn malloc(n: usize) -> ptr void;
    fn strcpy(d: ptr c_char, s: ptr const c_char) -> ptr c_char;
    fn strlen(s: ptr const c_char) -> usize;
}
fn foo(p: ptr S) -> i32 {
    var sp: ptr S = p;
    unsafe {
        return strlen((&(*sp).b[0]) as ptr c_char) as i32;
    }
}
fn bar(p: ptr S) -> i32 {
    var sp: ptr S = p;
    var bp: ptr c_char = null;
    unsafe {
        bp = (&(*sp).b[0]) as ptr c_char;
        return strlen(bp) as i32;
    }
}
fn main() -> i32 {
    var p: ptr S = null;
    var src: [8]c_char = ['a' as c_char, 'b' as c_char, 'c' as c_char, 'd' as c_char, 'e' as c_char, 'f' as c_char, 'g' as c_char, 0 as c_char];
    unsafe {
        p = (malloc(24 as usize) as ptr S);
        if (p != null) {
            (*p).a = 1;
            strcpy((&(*p).b[0]) as ptr c_char, (&src[0]) as ptr const c_char);
            if (foo(p) != 7 || bar(p) != 7) {
                abort();
            }
        }
    }
    return 0;
}
