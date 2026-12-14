// source: refs/rust/src/llvm-project/clang/test/Sema/builtin-masked.c
// tags: sema
// review: ok
// c-note: upstream is -fsyntax-only -verify (x86_64). SafeC has no
// ext_vector_type, no volatile / _Atomic / address-space pointer qualifiers
// and no pointer parameters that lower, so every vector type is an i32 lane
// count (v8i/v8b/v8f = 8, v2b = 2) and every `T *` is an i32 handle. The six
// builtins become stub fns whose arity and operand order mirror the C
// signatures; calls with the wrong argument count or the wrong vector kind
// (the expected-errors) are dropped, leaving the well-formed ones: masked
// load with and without a passthru, masked store / compress-store /
// expand-load and gather / scatter with matching lane counts, and the
// qualifier cases a/b/c where the pointer is plain. The volatile / const /
// _Atomic / address_space(999) pointer mismatches (expected-errors) cannot be
// expressed with plain i32 handles, so those calls are dropped, as are the
// `readonly`/`vol`/`atom` bodies that contain only such calls. The valid
// masked_load(mask, ptr, v) in `a` and masked_gather(mask, idx, ptr) in `b`
// are kept with the 2-element mask corrected to a matching 8-element one (the
// upstream v2b case is itself an expected-error). `test` is a reserved name
// (E114), so the test_* functions keep their C names and helpers are named
// ml/ms/mel/mcs/mg/msc. main is added and calls every kept function once with
// dummy arguments, returning 0.
fn ml(mask: i32, ptr: i32) -> i32 { return 0; }

fn ml3(mask: i32, ptr: i32, pass: i32) -> i32 { return 0; }

fn ms(mask: i32, val: i32, ptr: i32) -> void { }

fn mel(mask: i32, ptr: i32) -> i32 { return 0; }

fn mel3(mask: i32, ptr: i32, pass: i32) -> i32 { return 0; }

fn mcs(mask: i32, val: i32, ptr: i32) -> void { }

fn mg(mask: i32, idx: i32, ptr: i32) -> i32 { return 0; }

fn mg4(mask: i32, idx: i32, ptr: i32, pass: i32) -> i32 { return 0; }

fn msc(mask: i32, idx: i32, val: i32, ptr: i32) -> void { }

fn test_masked_load(mask: i32, mask2: i32, thru: i32) -> i32 {
    var r: i32 = 0;
    r += ml3(mask, 0, thru);
    return r;
}

fn test_masked_store(mask: i32, mask2: i32) -> void {
    ms(mask, 8, 0);
}

fn test_masked_expand_load(mask: i32, mask2: i32, thru: i32) -> i32 {
    var r: i32 = 0;
    r += mel3(mask, 0, thru);
    return r;
}

fn test_masked_compress_store(mask: i32, mask2: i32) -> void {
    mcs(mask, 8, 0);
}

fn test_masked_gather(mask: i32, idx: i32, mask2: i32, thru: i32) -> void {
    mg4(mask, idx, 0, thru);
}

fn test_masked_scatter(mask: i32, idx: i32, mask2: i32, val: i32) -> void {
    msc(mask, idx, val, 0);
}

fn a(mask: i32, v: i32) -> void {
    ml3(mask, 0, v);
}

fn b(mask: i32, idx: i32) -> void {
    mg(mask, idx, 0);
}

fn c(mask: i32, v: i32) -> void {
    ms(mask, v, 0);
}

fn as_fn(mask: i32, v: i32) -> void {
    ml(mask, 0);
    ms(mask, v, 0);
    mel(mask, 0);
    mg(mask, v, 0);
    msc(mask, v, v, 0);
}

fn main() -> i32 {
    var r: i32 = 0;
    r += test_masked_load(8, 2, 8);
    test_masked_store(8, 2);
    r += test_masked_expand_load(8, 2, 8);
    test_masked_compress_store(8, 2);
    test_masked_gather(8, 8, 2, 8);
    test_masked_scatter(8, 8, 2, 8);
    a(8, 8);
    b(8, 8);
    c(8, 8);
    as_fn(8, 8);
    return r;
}
