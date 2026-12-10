// xfail: a 'void' payload erases its field in the constructor (nsub 0) but pat_dpat keeps the written '_' as one subpattern (nsub 1); mat_specialize then allocates no row and stores into it (pat_matrix.c:156), so the compiler aborts with a runtime error instead of accepting Ok(_)
// q: Q126
fn empty_wild(r: Result(void, bool)) -> i32 {
    return match r {
        Result.Ok(_) => 0,
        Result.Err(b) => 1,
    };
}
