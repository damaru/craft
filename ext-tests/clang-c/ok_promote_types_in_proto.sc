// source: refs/rust/src/llvm-project/clang/test/Parser/promote_types_in_proto.c
// tags: parser
// review: ok
// c-note: upstream is a parse-only test (no expected diagnostics) for type
// promotion in prototypes: `functionPromotion(void f(char *const []))` declares
// a parameter that is a function taking an array-of-const-pointer, and
// `arrayPromotion(char * const argv[])` takes the adjusted array parameter;
// `whatever` passes argv and arrayPromotion itself to them. SafeC params cannot
// be functions-as-values that lower that way and ptr/arrays-of-ptr do not lower
// (local/global ptr, most derefs and null to a ptr param do not lower), so the
// function-typed parameter becomes a function-pointer parameter
// `(i32) -> i32` taking an i32 descriptor for the argv array -- the shape the
// promoted prototype describes -- and `char *const []` folds to that i32.
// `whatever` keeps its two calls (arrayPromotion(argv) and
// functionPromotion(arrayPromotion)), with descriptors standing in for argv.
// main is added (C had none); it calls whatever(0, 0).
fn functionPromotion(f: (i32) -> i32) -> i32 {
    return f(0);
}

fn arrayPromotion(argv: i32) -> i32 {
    return argv;
}

fn whatever(argc: i32, argv: i32) -> i32 {
    var r1: i32 = arrayPromotion(argv);
    var r2: i32 = functionPromotion(arrayPromotion);
    return r1 + r2 + argc;
}

fn main() -> i32 {
    if (whatever(0, 0) != 0) { return 1; }
    return 0;
}
