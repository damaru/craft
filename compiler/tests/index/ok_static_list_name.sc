// mode: run
// exit: 1
// q: Q101
// `list` is an ordinary name outside a dynamic file.
fn main() -> i32 {
    const list: [3]i32 = [1, 2, 3];
    const map: i32 = list[0];
    return map;
}
