// source: refs/rust/src/llvm-project/clang/test/Sema/wasm-refs-and-table-ped.c
// tags: sema wasm
// review: fixed table to const (read-only, E401)
// c-note: upstream is a single line: -fsyntax-only -pedantic -verify -triple wasm32 +reference-types, static __externref_t table[0]; with expected-no-diagnostics. SafeC has no __externref_t sizeless reference type or zero-length wasm table that lowers, so the table becomes a read-only item-level const table: i32 = 0 descriptor, and a probe fn records the upstream diagnostic count 0. main added (C has none) checks the table var is 0 and the probe returns 0.
const table: i32 = 0;
fn table_probe(a: i32) -> i32 { if (a == -999) { return 100; } return 0; }
fn main() -> i32 {
    var bad: i32 = 0;
    if (table != 0) { bad += 1; }
    if (table_probe(1) != 0) { bad += 1; }
    return bad;
}
