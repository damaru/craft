// source: refs/zig/test/safety/@enumFromInt-no_matching_tag_value
// tags: portable zig needs-libc
// c-note: @enumFromInt invalid tag panic kept as range check; exit(0) on invalid enum value, exit(1) otherwise, mirroring custom panic; u2 modelled as c_uchar masked to 2 bits
enum Foo { A, B, C }

extern "C" {
    fn exit(status: c_int) -> void;
}

fn bar(a: c_uchar) -> Foo {
    var t: c_uchar = (a & 3) as c_uchar;
    if (t as u32 > 2) {
        exit(0);
    }
    if (t == 0) {
        return Foo.A;
    }
    if (t == 1) {
        return Foo.B;
    }
    return Foo.C;
}

fn baz(x: Foo) -> void {
}

fn main() -> i32 {
    baz(bar(3));
    return 1;
}
