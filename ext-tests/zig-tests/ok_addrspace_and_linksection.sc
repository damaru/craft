// source: refs/zig/test/behavior/addrspace_and_linksection.zig
// tags: portable zig
// c-note: addrspace/linksection qualifiers dropped (no SafeC spelling); container const/var/fn values 123 kept and checked via plain variables and a helper fn
fn check_v(v: c_uint) -> i32 {
    var e: c_uint = 123;
    if (v != e) {
        return 1;
    }
    return 0;
}

fn f() -> c_uint {
    var r: c_uint = 123;
    return r;
}

fn main() -> i32 {
    const a: c_uint = 123;
    if (check_v(a) != 0) {
        return 1;
    }
    var g: c_uint = 123;
    if (check_v(g) != 0) {
        return 1;
    }
    if (check_v(f()) != 0) {
        return 1;
    }
    return 0;
}
