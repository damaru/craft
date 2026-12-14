// source: refs/rust/src/llvm-project/clang/test/Sema/attr-modular-format.c
// tags: sema
// review: ok
// c-note: upstream expects errors for modular_format without a format
// attribute, a string-literal first argument, duplicate aspects (dupe,
// multi_dupe), conflicting redeclarations of the same modular_format
// attribute with different arguments (diff_attr*, redecl), and multiple
// identical/conflicting attributes on one declaration (same_attr,
// diff_order), plus a warning for the L"" encoding prefix on lprintf.
// SafeC has no modular_format/format attributes and cannot define varargs
// functions (see ok_attr-format.sc), so each declaration becomes a plain
// fn with its fixed parameters (`const char *fmt` -> i32) returning its
// fmt argument; the conflicting-attribute declarations (same_attr,
// diff_attr*, multi_dupe, the single collapsed redecl) are kept as
// distinct fns so the shapes survive, but no diagnostic can be produced.
// Added main returning 0 (upstream is -fsyntax-only, no main).
fn printf(fmt: i32) -> i32 {
    return fmt;
}

fn myprintf(fmt: i32) -> i32 {
    return fmt;
}

fn string_impl_fn(fmt: i32) -> i32 {
    return fmt;
}

fn lprintf(fmt: i32) -> i32 {
    return fmt;
}

fn dupe(fmt: i32) -> i32 {
    return fmt;
}

fn multi_dupe(fmt: i32) -> i32 {
    return fmt;
}

fn same_attr(fmt: i32) -> i32 {
    return fmt;
}

fn diff_attr(fmt: i32) -> i32 {
    return fmt;
}

fn diff_attr2(fmt: i32) -> i32 {
    return fmt;
}

fn diff_attr3(fmt: i32) -> i32 {
    return fmt;
}

fn diff_order(fmt: i32) -> i32 {
    return fmt;
}

fn redecl(fmt: i32) -> i32 {
    return fmt;
}

fn main() -> i32 {
    if (printf(1) != 1) { return 1; }
    if (myprintf(2) != 2) { return 1; }
    return 0;
}
