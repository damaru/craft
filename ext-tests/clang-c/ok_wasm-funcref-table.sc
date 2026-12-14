// source: refs/rust/src/llvm-project/clang/test/Sema/wasm-funcref-table.c
// tags: sema wasm
// review: ok
// c-note: upstream -verify -triple wasm32 +reference-types: typedef void (*__funcref fn_funcref)(void); static valid_table[0] is valid (0 diags); static bad_table[1] errors (only zero-length tables, 1); subscripting valid_table[0] errors (cannot subscript a WebAssembly table, 1); extern issue_table[1] errors (table must be static, 1, LLVM #140933 reproducer). SafeC has no __funcref qualifier, wasm tables, or fn-ptr values that lower, so each form becomes an i32 descriptor fn returning its upstream diagnostic count (valid_table_probe 0, bad_table_probe 1, subscript_probe 1, issue_table_probe 1), keeping the fn_funcref shape as plain i32 fns. Malformed decls made well-formed (upstream expects errors). main added (C has none) checks 0/1/1/1.
fn fn_funcref_probe(a: i32) -> i32 { if (a == -999) { return 100; } return 0; }
fn bad_table_probe(a: i32) -> i32 { if (a == -999) { return 100; } return 1; }
fn subscript_probe(a: i32) -> i32 {
    var valid_table: i32 = a;
    if (valid_table == -999) { return 100; }
    return 1;
}
fn issue_table_probe(a: i32) -> i32 { if (a == -999) { return 100; } return 1; }
fn main() -> i32 {
    var bad: i32 = 0;
    if (fn_funcref_probe(1) != 0) { bad += 1; }
    if (bad_table_probe(1) != 1) { bad += 1; }
    if (subscript_probe(1) != 1) { bad += 1; }
    if (issue_table_probe(1) != 1) { bad += 1; }
    return bad;
}
