// source: refs/rust/src/llvm-project/clang/test/Parser/while-loop-outside-function.c
// tags: parser
// review: ok
// c-note: upstream expects "while loop outside of a function" errors for
// the file-scope whiles, and a conflicting-types error for overload_return
// (declared int(), defined void()). An ok_ file must check clean, so all
// loops move inside functions, overload_return takes one return type (i32),
// and the infinite `while(1){}` / `while(1);` bodies become bounded counted
// loops so the program terminates. main is added (the C test has none).
fn overload_return() -> i32 {
    var i: i32 = 0;
    while (i < 1) {
        i += 1;
    }
    while (i < 2) {
        i += 1;
    }
    return i;
}

fn correct() -> void {
    var i: i32 = 0;
    while (i < 1) {
        i += 1;
    }
    while (i < 2) {
        i += 1;
    }
}

fn main() -> i32 {
    var r: i32 = overload_return();
    correct();
    return r - 2;
}
