// source: refs/rust/src/llvm-project/clang/test/Sema/arm-mve-alias-attribute.c
// tags: sema arm
// review: fixed E401 migration: 1 read-only global `variable` became const
// c-note: The upstream file expects every `__clang_arm_builtin_alias`
// attribute use to be rejected. SafeC has no attributes, so the ok translation
// keeps only the declaration shape: six void functions with the same names and
// a file-scope `int variable`. The attributes and expected errors are dropped.
// No main upstream, so one is added that calls each function and reads the
// variable.
fn nop() -> void {
}

fn noparens() -> void {
}

fn emptyparens() -> void {
}

fn stringliteral() -> void {
}

fn integer() -> void {
}

fn twoargs() -> void {
}

const variable: i32 = 0;

fn main() -> i32 {
    nop();
    noparens();
    emptyparens();
    stringliteral();
    integer();
    twoargs();
    return variable;
}
