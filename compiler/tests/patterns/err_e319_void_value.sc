// expect: E319 line 5 col 19
// xfail: the E319 is raised, but exhaustiveness then aborts in pat_matrix.c:156: the DPat for Result.Ok(1) has one subpattern while the erased 'void' payload constructor has none, so a row is stored through a null pointer and no diagnostic is flushed
// q: Q126
fn f(r: Result(void, bool)) -> i32 {
    return match r {
        Result.Ok(1) => 0,
        default => 1,
    };
}
