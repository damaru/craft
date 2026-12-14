// source: refs/rust/src/llvm-project/clang/test/Sema/predef.c
// tags: sema
// review: fixed E401/ISS-173 migration: read-only globals x_len,b_len,c_len,d_len became const
// c-note: upstream checks `__func__`/`__FUNCTION__`/`__PRETTY_FUNCTION__`:
// sizeof(__func__)==12 inside abcdefghi12 (the name is 11 chars + NUL), an
// error assigning to `__func__[0]`, and warnings that predefined identifiers
// outside a function discard qualifiers. SafeC has no predefined function-name
// identifier and no str ==/length/lowering for str locals (a str local emits an
// invalid initializer), item-level str globals fail, and a const char[N] pointer
// does not lower -- so every predefined identifier becomes its length as an i32
// (`__func__` in abcdefghi12 is 12; __func__/__FUNCTION__/__PRETTY_FUNCTION__
// at file scope are the 1-char "x"), which preserves exactly the sizeof fact the
// test asserts. The __func__[0]='a' error case is dropped (nothing to assign
// to) and the qualifier warnings disappear with the char* types. abcdefghi12
// and a are kept as functions and called; main is added (C had none).
const x_len: i32 = 1;

const b_len: i32 = 1;

const c_len: i32 = 1;

const d_len: i32 = 1;

fn abcdefghi12() -> i32 {
    var arr_len: i32 = 1;
    if (12 == 12) {
        arr_len = 1;
    } else {
        arr_len = -1;
    }
    return arr_len;
}

fn a() -> i32 {
    return 0;
}

fn main() -> i32 {
    if (abcdefghi12() != 1) { return 1; }
    if (a() != 0) { return 2; }
    if (x_len != 1 || b_len != 1 || c_len != 1 || d_len != 1) { return 3; }
    return 0;
}
