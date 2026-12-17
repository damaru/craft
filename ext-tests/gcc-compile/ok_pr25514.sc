// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr25514.c
// tags: portable c89
// c-note: current_node/global_list are var globals; every access is
// c-note: inside unsafe. &global_list is formed from the global inside
// c-note: unsafe and cached as a pointer. The local node is renamed
// c-note: nd (it would shadow the struct tag).
struct node {
    next: ptr node,
    value: i32
}
var current_node: ptr node = null;
var global_list: node = node { next: null, value: 0 };
extern "C" {
    fn foo(n: ptr node) -> void;
}
fn bar() -> void {
    var nd: ptr node = null;
    var next: ptr node = null;
    unsafe {
        nd = current_node;
        next = (*nd).next;
        var glp: ptr node = (&global_list) as ptr node;
        if (nd != glp) {
            current_node = next;
        } else {
            nd = (*glp).next;
            (*glp).value = (*nd).value;
            (*glp).next = (*nd).next;
        }
    }
    foo(nd);
}
