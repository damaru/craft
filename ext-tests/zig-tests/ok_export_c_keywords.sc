// source: refs/zig/test/behavior/export_c_keywords.zig
// tags: portable zig
// c-note: C-keyword export names kept as ordinary SafeC identifiers with suffixed names; enum Id values preserved, @export aliases dropped
enum Id {
    ckw_var = 12,
    nonckw_var = 34,
    ckw_const = 56,
    nonckw_const = 78,
    ckw_fn = 910,
    nonckw_fn = 1112
}

fn float_fn() -> Id {
    return Id.ckw_fn;
}

fn some_non_c_keyword_function() -> Id {
    return Id.nonckw_fn;
}

fn main() -> i32 {
    var int_var: Id = Id.ckw_var;
    var some_non_c_keyword_variable: Id = Id.nonckw_var;
    var if_const: Id = Id.ckw_const;
    var some_non_c_keyword_constant: Id = Id.nonckw_const;
    if ((int_var as i32) != 12) { return 1; }
    if ((some_non_c_keyword_variable as i32) != 34) { return 1; }
    if ((if_const as i32) != 56) { return 1; }
    if ((some_non_c_keyword_constant as i32) != 78) { return 1; }
    if ((float_fn() as i32) != 910) { return 1; }
    if ((some_non_c_keyword_function() as i32) != 1112) { return 1; }
    return 0;
}
