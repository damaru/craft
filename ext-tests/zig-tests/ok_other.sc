// source: refs/zig/test/behavior/pub_enum/other.zig
// tags: portable zig
// c-note: pub_enum/other.zig only declares APubEnum {One,Two,Three} and size_t = u64 with no executable behaviour; kept as enum values and a usize alias stand-in, exercised by a main (size_t spelled usize, no type aliases in SafeC)
enum APubEnum { One, Two, Three }

fn main() -> i32 {
    var e: APubEnum = APubEnum.Two;
    if (e != APubEnum.Two) {
        return 1;
    }
    var n: usize = 42;
    if (n != 42) {
        return 1;
    }
    return 0;
}
