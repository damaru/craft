// q: Q152 Q167
// flags: -I compiler/std -I std
// mode: run
// exit: 3
// A splice of `meta.children` in item position (Option B): the position
// re-parses the elements' tokens as items, so the token-tree elements `fn`,
// `added`, `(`, ... of the quote's group become one item, not six.  The
// argument is a `token`-typed const, passed as its value (rules.md §B.1), so
// `decl` holds the quote and `children` walks it (meta.md §5.8).
// Q152: a literal name written in a quote stays private to the expansion, so
// the item the caller names arrives through `$name`, and the literal item
// `helper_anchor` is reachable only from inside the same expansion -- which is
// what the spliced `anchor` does.
// The program is run (`anchor() + added()` is 1 + 2): the three items are
// emitted as ordinary file-scope functions, and the `const SRC: token` that
// carries the argument has no run-time storage at all.
use meta = include(meta.sc);

const SRC: token = quote {
    fn added() -> i32 { return 2; }
};

comptime fn reemit(decl: token, name: token) -> token {
    const parts = meta.children(decl);
    return quote {
        fn helper_anchor() -> i32 { return 1; }
        fn $name() -> i32 { return helper_anchor(); }
        $parts
    };
}

reemit(SRC, anchor);

fn main() -> i32 {
    return anchor() + added();
}
