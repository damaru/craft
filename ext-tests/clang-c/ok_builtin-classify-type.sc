// source: refs/rust/src/llvm-project/clang/test/Sema/builtin-classify-type.c
// tags: sema
// review: fixed E401 migration: 1 read-only global `n` became const; earlier review: the local anonymous enum becomes item enum rbg; main added
// c-note: expected-no-diagnostics upstream. The C test checks
// __builtin_classify_type on many expression kinds through the array-length
// trick. SafeC has no __builtin_classify_type, no vectors, blocks, _BitInt,
// _Atomic or _Complex, so each object keeps its translatable type (i32,
// c_char, enum, ptr, f64, struct, union, [10]i32, str) and the classification
// checks are dropped. The enum keeps its negative first member, and the
// function-local anonymous `enum { red, green, blue }` is declared at item
// level as `rbg`; main added (C has none).
enum gcc_type_class {
    no_type_class = -1,
    void_type_class, integer_type_class, char_type_class,
    enumeral_type_class, boolean_type_class,
    pointer_type_class, reference_type_class, offset_type_class,
    real_type_class, complex_type_class,
    function_type_class, method_type_class,
    record_type_class, union_type_class,
    array_type_class, string_type_class,
    lang_type_class, opaque_type_class,
    bitint_type_class, vector_type_class,
}

enum rbg { red, green, blue }

struct S { a: i32, b: f32 }
union U { a: i32, b: f32 }

fn f() -> void {
}

fn foo() -> void {
    var i: i32 = 0;
    var c: c_char = 0;
    var enum_obj: rbg = rbg.red;  // enum { red, green, blue } declared at item level
    var pi: ptr i32 = null;
    var d: f64 = 0.0;
    var s_obj: S = S { a: 0, b: 0.0 };
    var u_obj: U = U { a: 0 };
    var arr: [10]i32 = [0, ..];
    var block: () -> void = f;
    var bitint: i16 = 0;
    var atomic_i: i32 = 0;
    var atomic_d: f64 = 0.0;
    var complex_i: i32 = 0;
    var complex_d: f64 = 0.0;
}

var block_extern: () -> void = f;
const n: i32 = 0;

fn main() -> i32 {
    foo();
    return n;
}
