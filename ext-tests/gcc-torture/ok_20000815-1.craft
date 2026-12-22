// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20000815-1.c
// tags: portable c89 needs-libc
// c-note: GNU bit-fields in write_data are 1-bit flags set to 0/1, so they
// c-note: become plain i32 fields sp, var_, nonscalar, all (field var renamed
// c-note: var_ because var is reserved). __builtin_memset of elt/writes and
// c-note: sizeof(elt) are replaced by explicit zero struct literals.
// c-note: helpers are defined before invalidate_memory (no forward decls).
// c-note: p->x is (*p).x; table/elt/field operations are in unsafe.
extern "C" {
    fn abort() -> void;
    fn exit(code: i32) -> void;
}
struct table_elt {
    exp: ptr void,
    next_same_hash: ptr table_elt,
    prev_same_hash: ptr table_elt,
    next_same_value: ptr table_elt,
    prev_same_value: ptr table_elt,
    first_same_value: ptr table_elt,
    related_value: ptr table_elt,
    cost: i32,
    mode: i32,
    in_memory: c_char,
    in_struct: c_char,
    is_const: c_char,
    flag: c_char,
}
struct write_data {
    sp: i32,
    var_: i32,
    nonscalar: i32,
    all: i32,
}
var table: [32]ptr table_elt = [null, ..];
fn cse_rtx_addr_varies_p(x: ptr void) -> i32 {
    return 0;
}
fn remove_from_table(x: ptr table_elt, y: i32) -> void {
    abort();
}
fn invalidate_memory(writes: ptr write_data) -> void {
    var i: i32 = 0;
    var p: ptr table_elt = null;
    var next: ptr table_elt = null;
    unsafe {
        var all: i32 = (*writes).all;
        var nonscalar: i32 = (*writes).nonscalar;
        for (i = 0; i < 31; i += 1) {
            for (p = table[i]; p != null; p = next) {
                next = (*p).next_same_hash;
                if ((*p).in_memory != 0
                    && (all != 0
                        || (nonscalar != 0 && (*p).in_struct != 0)
                        || cse_rtx_addr_varies_p((*p).exp) != 0)) {
                    remove_from_table(p, i);
                }
            }
        }
    }
}
fn main() -> i32 {
    var writes: write_data = write_data { sp: 0, var_: 0, nonscalar: 0, all: 0 };
    var elt: table_elt = table_elt {
        exp: null,
        next_same_hash: null,
        prev_same_hash: null,
        next_same_value: null,
        prev_same_value: null,
        first_same_value: null,
        related_value: null,
        cost: 0,
        mode: 0,
        in_memory: 0,
        in_struct: 0,
        is_const: 0,
        flag: 0,
    };
    elt.in_memory = 1;
    unsafe {
        table[0] = (&elt) as ptr table_elt;
    }
    writes.var_ = 1;
    writes.nonscalar = 1;
    invalidate_memory((&writes) as ptr write_data);
    return 0;
}
