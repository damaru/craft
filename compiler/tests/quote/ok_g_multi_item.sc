// xfail: an ordinary `fn @` call at item position is not an expansion site (hir_build_item.c expand_item_call accepts registered intrinsics only), so `decls(answer);` is ignored and the spliced item name is unresolved (E200)
// q: Q152
fn @decls(name: token) -> token {
    return quote {
        const BASE: i32 = 40;
        fn $name() -> i32 { return BASE + 2; }
    };
}

decls(answer);

fn main() -> i32 {
    return answer();
}
