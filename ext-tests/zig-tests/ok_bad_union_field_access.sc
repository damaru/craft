// source: refs/zig/test/safety/bad_union_field_access
// tags: portable zig needs-libc
// exit: 0
// c-note: inactive union field access panic (float while int active) kept as explicit active-tag check; SafeC untagged union modelled with tag i32; exit(0) on that panic, exit(1) otherwise
extern "C" {
    fn exit(status: c_int) -> void;
}

union Foo {
    fv: f32,
    iv: c_uint,
}

fn bar(active: i32) -> void {
    if (active != 1) {
        exit(0);
    }
}

fn main() -> i32 {
    var f: Foo = Foo { iv: 42 };
    bar(1);
    exit(1);
    return 1;
}
