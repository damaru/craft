// source: refs/rust/src/llvm-project/clang/test/Sema/arg-duplicate.c
// tags: sema c99
// review: ok
// c-note: upstream expects errors for the duplicate parameter `x` in the K&R
// definition of f3 and a warning for calling it with too many arguments. An
// ok_ test must be well formed, so f3 is written as a prototype with two
// distinct parameters (y, x) returning x + y, which is the C body. The f4 call
// uses the correct argument count; the "too many arguments" warning has no
// counterpart because SafeC checks argument counts as an error. main is added
// for the run-mode area.
fn f3(y: i32, x: i32) -> i32 {
    return x + y;
}

fn f4() -> void {
    f3(1, 1);
}

fn main() -> i32 {
    f4();
    return f3(1, 2) - 3;
}
