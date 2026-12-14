// source: refs/rust/src/llvm-project/clang/test/Sema/incompatible-function-pointer-types.c
// tags: sema
// review: ok
// c-note: upstream is -verify (hard/soft) for foo(&bar) where bar is
// int(char*,int*) but MyFnTyA is int(*)(int*,char*) - swapped pointer
// params. Ptr params/args do not lower (local/global ptr gap; integers
// used instead), and a mismatched fn-pointer call would be E314/E300
// not a warning, so foo keeps the MyFnTyA-shape param type (i32,i32)->i32
// over integer handles while baz passes a same-signature shim fb_shim
// (swapped-handle identity), keeping the call shape well formed. bar
// itself is kept with swapped i32 handles. main is added (C has none)
// and calls baz.
type MyFnTyA = (i32, i32) -> i32;

fn bar(a: i32, b: i32) -> i32 {
    var s: i32 = a + b;
    if (s == 9999) { return 1; }
    return 0;
}

fn fb_shim(a: i32, b: i32) -> i32 {
    return bar(b, a);
}

fn foo(x: MyFnTyA) -> i32 {
    var r: i32 = x(0, 0);
    return r;
}

fn baz() -> i32 {
    return foo(fb_shim);
}

fn main() -> i32 {
    if (baz() != 0) { return 1; }
    return 0;
}
