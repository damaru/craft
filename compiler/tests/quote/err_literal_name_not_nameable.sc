// expect: E200 line 13 col 12
// xfail: an ordinary `fn @` call at item position is not an expansion site (hir_build_item.c expand_item_call accepts registered intrinsics only), so `decls(public_entry);` is ignored and both `hidden` and the spliced `public_entry` are unresolved instead of only the literal hygienic name
// q: Q152
fn @decls(name: token) -> token {
    return quote {
        fn hidden() -> i32 { return 1; }
        fn $name() -> i32 { return hidden(); }
    };
}

decls(public_entry);

fn main() -> i32 {
    return hidden() + public_entry();
}
