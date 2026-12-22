// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20031031-2.c
// tags: portable c89 needs-libc
// c-note: the bodiless foo/bar/baz declarations become extern
// c-note: "C" fns; inline on put_web is dropped; its type
// c-note: parameter is renamed type_v (reserved word); the
// c-note: fall-through case list becomes one-or match arms with
// c-note: qualified enumerators.
enum node_type {
    INITIAL = 0,
    FREE,
    PRECOLORED,
    SIMPLIFY,
    SIMPLIFY_SPILL,
    SIMPLIFY_FAT,
    FREEZE,
    SPILL,
    SELECT,
    SPILLED,
    COALESCED,
    COLORED,
    LAST_NODE_TYPE
}
extern "C" {
    fn foo() -> void;
    fn bar() -> void;
    fn baz() -> void;
}
fn put_web(type_v: node_type) -> void {
    match (type_v) {
        node_type.INITIAL | node_type.FREE | node_type.FREEZE | node_type.SPILL => { foo(); }
        node_type.PRECOLORED => { bar(); }
        default => { baz(); }
    }
}
fn reset_lists() -> void {
    put_web(node_type.INITIAL);
}
