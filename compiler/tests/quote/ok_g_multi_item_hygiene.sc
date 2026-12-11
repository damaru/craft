// xfail: an ordinary `fn @` call at item position is not an expansion site (hir_build_item.c expand_item_call accepts registered intrinsics only), so the macro never runs and `public_entry` is unresolved (E200)
// q: Q152
fn @decls(name: token) -> token {
    return quote {
        fn helper() -> i32 { return 5; }
        fn $name() -> i32 { return helper(); }
    };
}

decls(public_entry);

fn main() -> i32 {
    return public_entry();
}
