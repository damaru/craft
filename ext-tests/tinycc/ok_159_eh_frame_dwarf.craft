// source: refs/tinycc/tests/tests2/159_eh_frame_dwarf.c
// tags: portable c89
// run: OK
fn f(x: i32) -> i32 { return x + 1; }
fn g(x: i32) -> i32 { return x * 2; }
fn main() -> i32 {
    if (f(1) == 2 && g(2) == 4) {
        return 0;
    }
    return 1;
}
