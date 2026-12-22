// source: refs/rust/src/llvm-project/clang/test/Sema/function-ptr.c
// tags: sema
// review: fixed E401: the mutated `func` global stays `var` and set_func's body is a statement-form unsafe block
// c-note: upstream -verify -pedantic expects three warnings about converting
// between void* and a function pointer (`func = p`, `p = func`, `return p`).
// Those conversions are the point of the C test, but a file-scope function
// pointer variable does not lower (global/local ptr do not lower) and there
// is no void* spelling, so the whole set is flattened to i32 handles: the
// typedef `unary_int_func` becomes the fn type (i32) -> i32, `func` becomes
// an i32 handle holding the fn-pointer-as-integer 0, and set_func(p: i32)
// stores p into that handle and returns it, keeping the two assignment
// shapes and the return shape with the warning-producing conversions now
// plain i32 moves. main is added (upstream has none, -fsyntax-only style)
// and calls set_func(0), returning 0.
type unary_int_func = (i32) -> i32;

var func: i32 = 0;
fn set_func(p: i32) -> i32 {
    // func is a mutated global, so writing and reading it is unsafe (E401).
    var q: i32 = 0;
    unsafe {
        func = p;
        q = func;
    }
    return q;
}

fn main() -> i32 {
    return set_func(0);
}
