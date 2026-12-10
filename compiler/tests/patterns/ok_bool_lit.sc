// xfail: bool literal patterns are rejected at parse time: p_binder fails every TK_KW as E113 ('true' is a reserved word) before its literal branch, so 'true'/'false' never reach the pattern literal path
// q: Q121
fn is_zero(b: bool) -> i32 {
    return match b {
        true => 0,
        false => 1,
    };
}
