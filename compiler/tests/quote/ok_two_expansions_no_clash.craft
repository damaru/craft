// q: Q152
// Two expansions of the same macro write the same declaration name into the
// same scope.  They must not clash: each expansion's declarations carry that
// expansion's origin stamp (HirDef.hyg), and scope_declare only reports a
// clash for the same name AND the same stamp.  Before hygiene was wired into
// the HIR builder both defs carried stamp 0 and the second expansion was
// E201/E301.
comptime fn mk() -> token {
    return quote { const tmp: i32 = 1; };
}

mk();
mk();

fn main() -> i32 {
    const tmp: i32 = 2;
    return tmp;
}
