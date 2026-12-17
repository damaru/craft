// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr37380.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the forward-declared structs are defined before use; the
// c-note: empty gimple_seq_d gains a dummy field. The iterator
// c-note: field ptr is renamed ptrf (ptr is not a usable field
// c-note: name here). __inline__ is dropped.
type gimple = ptr void;
struct basic_block_def {
    dummy: i32,
}
struct gimple_seq_node_d {
    stmt: gimple,
    next: ptr gimple_seq_node_d,
}
struct gimple_seq_d {
    dummy: i32,
}
type basic_block = ptr basic_block_def;
type gimple_seq_node = ptr gimple_seq_node_d;
type gimple_seq = ptr gimple_seq_d;
struct gimple_stmt_iterator {
    ptrf: gimple_seq_node,
    seq: gimple_seq,
    bb: basic_block,
}
extern "C" {
    fn exit(status: i32) -> void;
}
fn gsi_start(seq: gimple_seq) -> gimple_stmt_iterator {
    var i: gimple_stmt_iterator = gimple_stmt_iterator { seq: seq };
    return i;
}
fn gsi_end_p(i: gimple_stmt_iterator) -> c_uchar {
    if (i.ptrf == null) {
        return 1;
    }
    return 0;
}
fn gsi_next(i: ptr gimple_stmt_iterator) -> void {
    unsafe {
        var nd: gimple_seq_node = (*i).ptrf;
        (*i).ptrf = (*nd).next;
    }
}
fn gsi_stmt(i: gimple_stmt_iterator) -> gimple {
    unsafe {
        var nd: gimple_seq_node = i.ptrf;
        return (*nd).stmt;
    }
}
fn c_warn_unused_result(seq: gimple_seq) -> void {
    var i: gimple_stmt_iterator = gsi_start(seq);
    while (gsi_end_p(i) == 0) {
        var g: gimple = gsi_stmt(i);
        if (g == null) {
            exit(0);
        }
        gsi_next((&i) as ptr gimple_stmt_iterator);
    }
}
