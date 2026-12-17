// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/920810-1.c
// tags: portable c89 needs-libc
// c-note: Pointer field access, malloc/memcpy casts and sizeof uses are
// c-note: inside unsafe where they dereference a ptr. clas->size is
// c-note: (*clas).size (no auto-deref in SafeC).
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
    fn malloc(n: usize) -> ptr void;
    fn memcpy(d: ptr void, s: ptr const void, n: usize) -> ptr void;
    fn memset(d: ptr void, c: c_int, n: usize) -> ptr void;
}
struct t { super: ptr void, name: i32, size: i32 }
fn f(clas: ptr t, size: i32) -> ptr t {
    var child: ptr t = null;
    unsafe {
        child = malloc(size as usize) as ptr t;
        var r: ptr void = memcpy(child as ptr void, clas as ptr const void, ((*clas).size) as usize);
        (*child).super = clas as ptr void;
        (*child).name = 0;
        (*child).size = size;
    }
    return child;
}
fn main() -> i32 {
    var foo: t = t { super: null, name: 0, size: 0 };
    unsafe {
        var r: ptr void = memset((&foo) as ptr void, 37, sizeof(t));
    }
    foo.size = sizeof(t) as i32;
    var bar: ptr t = f((&foo) as ptr t, sizeof(t) as i32);
    unsafe {
        if ((*bar).super != ((&foo) as ptr void) || (*bar).name != 0 || (*bar).size != (sizeof(t) as i32)) { abort(); }
    }
    exit(0);
    return 0;
}
