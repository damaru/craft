// source: refs/rust/src/llvm-project/clang/test/Parser/ms-if-exists.c
// tags: parser msvc
// review: fixed added the missing main, made the unused var23/var244 const, and corrected the if_exists_creates_no_scope expectation to 1
// c-note: expected-no-diagnostics upstream. __if_exists(T)/__if_not_exists(T)
// compile a block only when T does/does not exist and do not create a scope;
// the file relies on that by writing deliberately invalid code in the dead
// blocks. SafeC has no __if_exists, so each block is resolved by hand: Type
// exists (keep the __if_exists(Type) bodies, drop __if_not_exists(Type)), and
// Type_not does not (drop __if_exists(Type_not), keep
// __if_not_exists(Type_not)). Blocks do create a scope in SafeC, so x is
// declared in the function scope to keep the "x is visible after the block"
// property.
struct Type {
}

fn test_if_exists_stmts() -> void {
    var b: i32 = 0;
    b += 1;
    b += 1;
    b += 1;
    b += 1;
}

fn if_exists_creates_no_scope() -> i32 {
    var x: i32 = 0;
    x += 1;
    return x;
}

const var23: i32 = 0;
const var244: i32 = 0;

fn test_if_exists_init_list() -> void {
    var array1: [3]i32 = [0, 2, 3];
    var array2: [2]i32 = [0, 3];
    var array3: [3]i32 = [0, 2, 3];
    var array4: [2]i32 = [0, 3];
}

fn test_nested_if_exists() -> void {
    var x: i32 = 42;
    x += 1;
}

fn main() -> i32 {
    var bad: i32 = 0;
    test_if_exists_stmts();
    if (if_exists_creates_no_scope() != 1) { bad += 1; }
    test_if_exists_init_list();
    test_nested_if_exists();
    if (var23 != 0) { bad += 1; }
    if (var244 != 0) { bad += 1; }
    return bad;
}
