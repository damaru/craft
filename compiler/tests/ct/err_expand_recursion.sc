// CM-H1: a `comptime fn` whose quote expands to a call to itself recurses in the
// caller's builder, and every level used to get a fresh CtCtx and so a fresh
// fuel budget: the only bound was the C stack, which overflowed (rc 1 from
// ASan, no diagnostic).  Compile-time code is bounded by the fuel budget of
// language.md §3.2 and by the interpreter's call-depth limit of 256
// (ct_ctx_new), and both now apply to the whole expansion tree, so the same
// program reports E600 naming the macro.
// expect: E600 line 11
// q: Q4
comptime fn rec() -> expr {
    return quote { rec() };
}

fn main() -> i32 {
    return rec();
}
