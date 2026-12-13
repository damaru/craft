// expect: E313 line 15
// q: Q83
// An integer literal is range-checked after inference: a value that does not
// fit u64 at all is not silently clamped to UINT64_MAX (SY-H1).  The lexer
// saturates the value and marks the token TF_BIGINT; the node keeps that as
// NF_OVERFLOW, which is what the literal's range rule reports.  The
// neighbouring 18446744073709551615 is the largest value that does fit, and
// must still be accepted.
fn ok() -> u64 {
    const M: u64 = 18446744073709551615;
    return M;
}

fn f() -> u64 {
    const N: u64 = 18446744073709551616;
    return N;
}
