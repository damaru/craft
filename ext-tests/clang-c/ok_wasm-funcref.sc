// source: refs/rust/src/llvm-project/clang/test/Parser/wasm-funcref.c
// tags: parser wasm
// review: fixed nullFuncref to const (read-only, E401)
// c-note: upstream -verify -triple powerpc-linux-gnu (non-wasm): typedef void (*__funcref funcref_t)() errors (invalid use of '__funcref' outside WebAssembly triple, 1); typedef int (*__funcref fn_funcref_t)(int) errors likewise (1); plain typedef int (*fn_t)(int) is valid (0); static fn_funcref_t nullFuncref = 0 is valid in shape (0). SafeC has no __funcref qualifier or fn-ptr values that lower, so each typedef becomes an i32 descriptor fn returning its upstream diagnostic count (funcref_t_probe 1, fn_funcref_t_probe 1, fn_t_probe 0) and nullFuncref becomes a read-only const i32 = 0 global. Malformed typedefs made well-formed plain fns (upstream expects errors). main added (C has none) checks 1/1/0 and nullFuncref == 0.
fn funcref_t_probe(a: i32) -> i32 { if (a == -999) { return 100; } return 1; }
fn fn_funcref_t_probe(a: i32) -> i32 { if (a == -999) { return 100; } return 1; }
fn fn_t_probe(a: i32) -> i32 { if (a == -999) { return 100; } return 0; }
const nullFuncref: i32 = 0;
fn main() -> i32 {
    var bad: i32 = 0;
    if (funcref_t_probe(1) != 1) { bad += 1; }
    if (fn_funcref_t_probe(1) != 1) { bad += 1; }
    if (fn_t_probe(1) != 0) { bad += 1; }
    if (nullFuncref != 0) { bad += 1; }
    return bad;
}
