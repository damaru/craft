// source: refs/zig/test/behavior/pub_enum.zig
// tags: portable zig
// c-note: imported pub enum flattened to local enum; imported size_t cast modelled as usize value 42
enum APubEnum { One, Two, Three }

fn pubEnumTest(foo: APubEnum) -> i32 {
    if (foo == APubEnum.Two) {
        return 0;
    }
    return 1;
}

fn main() -> i32 {
    var r: i32 = pubEnumTest(APubEnum.Two);
    if (r != 0) {
        return 1;
    }
    var v: usize = 42;
    if (v != 42) {
        return 1;
    }
    return 0;
}
