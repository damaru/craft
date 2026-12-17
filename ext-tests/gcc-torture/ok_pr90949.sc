// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr90949.c
// tags: portable c99 needs-libc gcc-ext
// c-note: noipa/noinline dropped; the global array space is renamed
// c-note: space_arr (space is reserved in SafeC); sizeof(struct Node)
// c-note: in the my_malloc call is the literal 8; my_puts argument
// c-note: is a local c_char array; field accesses are in unsafe.
extern "C" {
    fn abort() -> void;
}
struct Node { child: ptr Node }
var space_arr: [2]Node = [Node { child: null }, Node { child: null }];
fn my_puts(s: ptr const c_char) -> void {
}
fn my_free(p: ptr void) -> void {
}
fn my_malloc(bytes: i32) -> ptr Node {
    var r: ptr Node = null;
    unsafe {
        r = (&space_arr[0]) as ptr Node;
    }
    return r;
}
fn walk(module: ptr Node, cleanup: i32) -> void {
    if (module == null) {
        return;
    }
    var mp: ptr Node = module;
    if (cleanup == 0) {
        var sarr: [11]c_char = ['N' as c_char, 'o' as c_char, ' ' as c_char, 'c' as c_char, 'l' as c_char, 'e' as c_char, 'a' as c_char, 'n' as c_char, 'u' as c_char, 'p' as c_char, 0];
        my_puts((&sarr[0]) as ptr const c_char);
    }
    var child: ptr Node = null;
    unsafe {
        child = (*mp).child;
    }
    walk(child, cleanup);
    if (cleanup != 0) {
        var vp: ptr void = null;
        unsafe {
            vp = mp as ptr void;
        }
        my_free(vp);
    }
}
fn main() -> i32 {
    var node: ptr Node = my_malloc(8);
    unsafe {
        (*node).child = null;
    }
    walk(node, 1);
    return 0;
}
