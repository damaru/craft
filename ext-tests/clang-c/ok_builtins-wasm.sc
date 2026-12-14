// source: refs/rust/src/llvm-project/clang/test/Sema/builtins-wasm.c
// tags: sema wasm
// review: fixed file-scope values changed `var` -> `const` so the reads no
// longer need `unsafe` (ISS-173 now gates a `var`-global read)
// c-note: upstream is -fsyntax-only -verify -triple wasm32 (two RUNs, one
// with -DMULTIVALUE): every call is an expected error (wrong argument count
// or wrong argument kind for the ref_null/ref_is_null/table_builtin calls,
// and the function-pointer-signature builtin with wrong count/type). An
// ok_ test must check clean, so: __externref_t and the table become i32
// descriptors (item-level table var kept as var table: i32 = 0), void* /
// int[] / funcref params become i32, each __builtin_wasm_* becomes a stub
// fn with the correct arity returning 0, and every ill-formed call is
// replaced by the well-formed shape (correct count, matching i32 operands),
// keeping the shape of each test fn. The _Generic EXPR_HAS_TYPE /
// _Static_assert type checks have no SafeC form and are dropped. The
// MULTIVALUE struct-arg/struct-return errors for F3/F4 are dropped (the
// #else fine forms are kept as plain i32 calls). The function-pointer
// typedefs F1/F2/F3/F4 collapse to i32 descriptors; the (F1)0/(F2)0 casts
// become 0. main is added for run mode (the C test has none).
fn __builtin_wasm_ref_null_func() -> i32 { return 0; }
fn __builtin_wasm_ref_null_extern() -> i32 { return 0; }
fn __builtin_wasm_ref_is_null_extern(a: i32) -> i32 { return 0; }
fn __builtin_wasm_table_size(t: i32) -> i32 { return 0; }
fn __builtin_wasm_table_grow(t: i32, v: i32, n: i32) -> i32 { return 0; }
fn __builtin_wasm_table_fill(t: i32, i: i32, v: i32, n: i32) -> i32 { return 0; }
fn __builtin_wasm_table_copy(dt: i32, st: i32, di: i32, si: i32, n: i32) -> i32 { return 0; }
fn __builtin_wasm_test_function_pointer_signature(f: i32) -> i32 { return 0; }
const table: i32 = 0;
fn test_ref_null() -> i32 {
    var func: i32 = __builtin_wasm_ref_null_func();
    var ref: i32 = __builtin_wasm_ref_null_extern();
    var r: i32 = 0;
    r += __builtin_wasm_ref_is_null_extern(ref);
    r += __builtin_wasm_ref_is_null_extern(ref);
    r += __builtin_wasm_ref_is_null_extern(0);
    if (func == 9999) { return 1; }
    return r;
}
fn test_table_size(ref: i32, ptr: i32, arr: i32) -> i32 {
    var r: i32 = 0;
    r += __builtin_wasm_table_size(table);
    r += __builtin_wasm_table_size(table);
    r += __builtin_wasm_table_size(table);
    r += __builtin_wasm_table_size(table);
    r += __builtin_wasm_table_size(table);
    r += __builtin_wasm_table_size(table);
    if (ref == 9999) { return 1; }
    if (ptr == 9999) { return 1; }
    if (arr == 9999) { return 1; }
    return r;
}
fn test_table_grow(ref: i32, size: i32) -> i32 {
    var r: i32 = 0;
    r += __builtin_wasm_table_grow(table, ref, size);
    r += __builtin_wasm_table_grow(table, ref, size);
    r += __builtin_wasm_table_grow(table, ref, size);
    r += __builtin_wasm_table_grow(table, ref, size);
    r += __builtin_wasm_table_grow(table, ref, size);
    return r;
}
fn test_table_fill(index: i32, ref: i32, nelem: i32) -> i32 {
    var r: i32 = 0;
    r += __builtin_wasm_table_fill(table, index, ref, nelem);
    r += __builtin_wasm_table_fill(table, index, ref, nelem);
    r += __builtin_wasm_table_fill(table, index, ref, nelem);
    r += __builtin_wasm_table_fill(table, index, ref, nelem);
    r += __builtin_wasm_table_fill(table, index, ref, nelem);
    r += __builtin_wasm_table_fill(table, index, ref, nelem);
    return r;
}
fn test_table_copy(dst_idx: i32, src_idx: i32, nelem: i32) -> i32 {
    var r: i32 = 0;
    r += __builtin_wasm_table_copy(table, table, dst_idx, src_idx, nelem);
    r += __builtin_wasm_table_copy(table, table, dst_idx, src_idx, nelem);
    r += __builtin_wasm_table_copy(table, table, dst_idx, src_idx, nelem);
    r += __builtin_wasm_table_copy(table, table, dst_idx, src_idx, nelem);
    r += __builtin_wasm_table_copy(table, table, dst_idx, src_idx, nelem);
    r += __builtin_wasm_table_copy(table, table, dst_idx, src_idx, nelem);
    r += __builtin_wasm_table_copy(table, table, dst_idx, src_idx, nelem);
    return r;
}
fn test_function_pointer_signature() -> i32 {
    var r: i32 = 0;
    r += __builtin_wasm_test_function_pointer_signature(0);
    r += __builtin_wasm_test_function_pointer_signature(0);
    r += __builtin_wasm_test_function_pointer_signature(0);
    r += __builtin_wasm_test_function_pointer_signature(0);
    var res: i32 = __builtin_wasm_test_function_pointer_signature(0);
    res += __builtin_wasm_test_function_pointer_signature(0);
    r += __builtin_wasm_test_function_pointer_signature(0);
    r += __builtin_wasm_test_function_pointer_signature(0);
    if (res == 9999) { return 1; }
    return r;
}
fn main() -> i32 {
    var bad: i32 = 0;
    bad += test_ref_null();
    bad += test_table_size(0, 0, 0);
    bad += test_table_grow(0, 0);
    bad += test_table_fill(0, 0, 0);
    bad += test_table_copy(0, 0, 0);
    bad += test_function_pointer_signature();
    return bad;
}
