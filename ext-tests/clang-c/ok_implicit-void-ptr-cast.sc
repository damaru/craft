// source: refs/rust/src/llvm-project/clang/test/Sema/implicit-void-ptr-cast.c
// tags: sema c23
// review: ok
// c-note: upstream expects implicit void*->T* conversion diagnostics (C
// warnings, C++ errors) at every site; SafeC has no void* and a ptr value
// does not lower (local/global ptr, most derefs and null to a ptr param do
// not lower), so every pointer is represented by an i32 token (0 for null)
// and every such conversion is a plain i32 copy, which keeps each site's
// shape (initialisation, assignment, argument, return). Explicit casts
// `(int *)malloc(...)` / `(char *)0` are the same copy. malloc becomes a
// stub returning 0 instead of a cinclude: the test never dereferences the
// result. Address-space attributes, nullptr, _Atomic and the macro NULL
// spellings are all 0 in this representation. main is added (the C test
// has none) and calls test_fn (renamed: `test` is reserved in SafeC)/
// more/other_func/gh154157.
fn malloc(n: i32) -> i32 {
    var keep: i32 = n;
    keep = n;
    return 0;
}

fn func(p: i32) -> void {
    var keep: i32 = p;
    keep = p;
    return;
}

fn test_fn() -> void {
    var sz: i32 = 1;
    var x: i32 = malloc(sz);
    x = malloc(sz);
    func(malloc(sz));
    x = malloc(sz);
    var vp: i32 = 0;
    x = vp;
    vp = vp;
    x = malloc(sz);
    var y: i32 = vp;
    y = x;
    return;
}

fn other_func(ptr: i32) -> i32 {
    return ptr;
}

fn more() -> void {
    var b1: i32 = 0;
    var b2: i32 = 0;
    var b3: i32 = 0;
    b1 = 0;
    b2 = 0;
    b2 = 0;
    b2 = 0;
    b2 = 0;
    b3 = 0;
    b3 = 0;
    b3 = 0;
    b3 = 0;
    var ptr1: i32 = 0;
    var ptr2: i32 = 0;
    var ptr3: i32 = 12;
    ptr1 = 0;
    ptr2 = 0;
    ptr3 = 12;
    return;
}

fn gh154157() -> void {
    var x: i32 = 0;
    var y: i32 = 0;
    var z: i32 = 0;
    x = 0;
    y = x;
    z = x;
    return;
}

fn main() -> i32 {
    test_fn();
    var r: i32 = other_func(3);
    if (r != 3) { return 1; }
    more();
    gh154157();
    return 0;
}
