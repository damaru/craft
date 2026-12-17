// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr41463.c
// tags: portable c89 needs-libc needs-cpp gcc-ext
// c-note: the forward union declaration is dropped (pointer fields
// c-note: resolve to the later definition); a is declared [1] but
// c-note: C accesses a[1], so accesses go through a ptr ptr
// c-note: tree_node to a[0] with pointer arithmetic. malloc comes
// c-note: from cinclude stdlib.h; sizeof(tree_node) type-checks and
// c-note: is kept; __attribute__((noinline)) is dropped. The global
// c-note: union is a var global built/accessed in unsafe.
extern "C" {
    fn abort() -> void;
}
use libc = cinclude("stdlib.h");
struct tree_common {
    a: i32,
    b: c_long,
    c: c_long,
    p: ptr void,
    d: i32
}
struct other_tree {
    common: tree_common,
    arr: [14]i32
}
struct tree_vec {
    common: tree_common,
    length: i32,
    a: [1]ptr tree_node
}
union tree_node {
    othr: other_tree,
    vec: tree_vec
}
var global_u: tree_node = tree_node { othr: other_tree { common: tree_common { a: 0, b: 0, c: 0, p: null, d: 0 }, arr: [0, ..] } };
fn foo(p: ptr tree_node, i: i32) -> ptr tree_node {
    var pp: ptr tree_node = p;
    var r: ptr tree_node = null;
    unsafe {
        var base: ptr ptr tree_node = (&(*pp).vec.a[0]) as ptr ptr tree_node;
        base[i] = null;
        var q: ptr ptr tree_node = base + (1 as usize);
        *q = (&global_u) as ptr tree_node;
        r = base[i];
    }
    return r;
}
fn main() -> i32 {
    var p: ptr tree_node = null;
    unsafe {
        p = libc.malloc(sizeof(tree_node)) as ptr tree_node;
    }
    var gp: ptr tree_node = null;
    unsafe {
        gp = (&global_u) as ptr tree_node;
    }
    if (foo(p, 1) != gp) {
        abort();
    }
    return 0;
}
