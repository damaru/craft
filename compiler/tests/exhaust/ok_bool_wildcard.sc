// q: Q121
// A `_` arm exhausts a bool scrutinee (boolean literals in patterns are
// rejected by the parser, see err_e302_bool_missing.sc).
// warn: lint:unreachable_code line 9
fn f(b: bool) -> i32 {
    match b {
        _ => { return 0; }
    };
    return 1;
}
