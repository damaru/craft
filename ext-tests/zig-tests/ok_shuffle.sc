// source: refs/zig/test/behavior/shuffle.zig
// tags: portable zig
// c-note: @shuffle vector permutation modelled with plain arrays; mask semantics kept (non-negative picks a, ~i picks b) for the main int case
fn main() -> i32 {
    var v: [4]i32 = [2147483647, 0 - 2, 30, 40];
    var x: [4]i32 = [1, 2147483647, 3, 4];
    var res: [4]i32 = [0, 0, 0, 0];
    res[0] = v[0];
    res[1] = x[1];
    res[2] = v[3];
    res[3] = x[0];
    if (res[0] != 2147483647) { return 1; }
    if (res[1] != 3) { return 1; }
    if (res[2] != 40) { return 1; }
    if (res[3] != 4) { return 1; }
    return 0;
}
