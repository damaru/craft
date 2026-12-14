// source: refs/zig/test/behavior/decl_literals.zig
// tags: portable zig
// c-note: decl literals (.foo/.init()) modelled as plain struct values and init fn; optional/pointer decl variants kept as values, expect() failures become return 1
struct S {
    x: c_uint,
}

fn s_init() -> S {
    return S { x: 123 };
}

fn s_init_err(err: bool) -> S {
    if (err) {
        return S { x: 0 };
    }
    return S { x: 123 };
}

fn main() -> i32 {
    var val: S = S { x: 123 };
    if (val.x != 123) {
        return 1;
    }
    var val2: S = s_init();
    if (val2.x != 123) {
        return 1;
    }
    var val3: S = s_init_err(false);
    if (val3.x != 123) {
        return 1;
    }
    return 0;
}
