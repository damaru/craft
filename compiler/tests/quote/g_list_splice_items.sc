// q: Q152 Q167
// flags: -I compiler/std -I std
// xfail: item-level calls to a user `fn @` are not expanded (expand_item_call handles registered intrinsics only), so the decl quote and `$parts` never instantiate
use meta = include(meta.sc);

const SRC = quote {
    fn added() -> i32 { return 2; }
};

fn @reemit(decl: token) -> token {
    const parts = meta.children(decl);
    return quote {
        fn anchor() -> i32 { return 1; }
        $parts
    };
}

reemit(SRC);

fn main() -> i32 {
    return anchor() + added();
}
