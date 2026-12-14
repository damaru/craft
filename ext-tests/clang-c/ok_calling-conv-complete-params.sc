// source: refs/rust/src/llvm-project/clang/test/Sema/calling-conv-complete-params.c
// tags: sema msvc
// review: ok
// c-note: upstream (-verify, -triple *-win32, also C++) expects
// "parameter 'p' must have a complete type" errors for stdcall/fastcall
// (i386 only) and vectorcall on incomplete `struct Foo`, plus notes at
// the forward declaration. SafeC has no calling-convention qualifiers
// and no incomplete-struct parameters, so Foo is completed with an i32
// field (empty structs fail) and the three functions are plain fns
// taking Foo by value; the function-pointer globals keep their
// assignments. The C++ TemplateWrapper part is dropped (no templates in
// the C-equivalent subset). Main added (no C main).
struct Foo {
    x: i32
}

fn fwd_std(p: Foo) -> void {
}

fn fwd_fast(p: Foo) -> void {
}

fn fwd_vector(p: Foo) -> void {
}

var fp_fwd_std: (Foo) -> void = fwd_std;
var fp_fwd_fast: (Foo) -> void = fwd_fast;
var fp_fwd_vector: (Foo) -> void = fwd_vector;

fn main() -> i32 {
    var v: Foo = Foo { x: 0 };
    fwd_std(v);
    fwd_fast(v);
    fwd_vector(v);
    return 0;
}
