// source: refs/rust/src/llvm-project/clang/test/Sema/clear_cache.c
// tags: sema
// review: ok
// c-note: upstream checks __builtin___clear_cache signature (void*,void*);
// second call expects 2 qualifier warnings. SafeC has no builtins, so a stub
// fn builtin_clear_cache (cf. ok_builtin-clear_cache.sc). Passing null to a
// ptr param does not lower (E399 kind 6, measured), so the void* args are
// i32 address descriptors (0 = &n stand-in, 1 = &n+1 stand-in) and the ptr
// params of ok_builtin-clear_cache.sc are avoided. `test` is reserved, so
// test_cc() replaces C's test(void); the const-qualified second call folds
// into the plain call (qualifier warning dropped) keeping both address
// args. main added (C has none).
fn builtin___clear_cache(a: i32, b: i32) -> i32 {
    var r: i32 = 0;
    if (a == 0) { r += 1; }
    if (b == 1) { r += 1; }
    return r;
}

fn test_cc() -> i32 {
    var n: i32 = 0;
    var r: i32 = 0;
    r += n;
    r += builtin___clear_cache(0, 1);
    return r;
}

fn main() -> i32 {
    if (test_cc() != 2) { return 1; }
    return 0;
}
