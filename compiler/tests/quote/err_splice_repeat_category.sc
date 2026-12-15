// CM-H4: a splice is checked at every occurrence, not only at its first.
// `$xs` is a rest parameter of three arguments and `[$xs]` splices all three,
// which is legal; the second `$xs` lands where one expression is expected.
// Before this, the slot was marked bound on the first occurrence and every
// later splice returned ok, so the second one silently became its *first*
// element: the program was accepted (rc 0) and `--dump-hir` showed
// `return (lit 10)`, with 20 and 30 dropped on the floor.
// expect: E604 line 13 col 36
// q: Q152
comptime fn m(name: token, xs: ...expr) -> token {
    return quote {
        const A: [3]i32 = [$xs];
        fn $name() -> i32 { return $xs; }
    };
}

m(entry, 10, 20, 30);

fn main() -> i32 {
    return 0;
}
