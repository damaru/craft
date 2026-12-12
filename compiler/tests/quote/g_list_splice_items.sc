// q: Q152 Q167
// flags: -I compiler/std -I std
// xfail: `meta.children` of the `token` parameter `decl` is empty: the argument `SRC` is syntax (Q48: a token argument is unevaluated, so `decl` holds the identifier `SRC`, not the const's quote), and `fn anchor` is a literal quote name that Q152 makes hygienic, so the caller cannot name it. Not a list-splice defect: the sequence machinery grows an item-list splice to N siblings when the slice holds items.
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
