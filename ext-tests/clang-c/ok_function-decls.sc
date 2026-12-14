// source: refs/rust/src/llvm-project/clang/test/Parser/function-decls.c
// tags: parser
// review: ok
// c-note: upstream is -ast-print only (expected-no-diagnostics); it parses
// three complex declarators inside sizeof and never calls them. SafeC has no
// function-returning-a-function-pointer type spelled that way and sizeof of
// a function type does not lower, so each sizeof operand becomes a named
// fn type alias (type X = ...; fn pointer types are written (args) -> ret)
// and the sizeof reads become calls to small stubs returning 0: the three
// signatures are kept as named types f1_t/f2_t/f3_t, every result is 0, and
// foo sums them, so main (added; upstream has none) returns 0. The first
// type `void (*(*)())()` is a pointer to a function returning a pointer to a
// function returning void; it is flattened to its innermost component
// () -> void, the intermediate pointer levels having no SafeC spelling that
// lowers. The second keeps (i32, f32, ...): SafeC has no variadic
// parameters, so the ... is dropped. In the third, the nested parameter
// declarators are kept: void (*argb)(double) -> (f64) -> void and the return
// type void* -> i32 handle, since ptr params/returns do not lower. The
// parameter names arga/argb/Y/Z are dropped (SafeC fn types are unnamed).
type f1_t = () -> void;
type f2_t = (i32, f32) -> i32;
type f3_inner = (f64) -> void;
type f3_t = (i32, f3_inner) -> i32;

fn sizeof_f1() -> i32 { return 0; }

fn sizeof_f2() -> i32 { return 0; }

fn sizeof_f3() -> i32 { return 0; }

fn foo() -> i32 {
    var x: i32 = 0;
    x = sizeof_f1();
    x = sizeof_f2();
    x = sizeof_f3();
    return x;
}

fn main() -> i32 {
    return foo();
}
