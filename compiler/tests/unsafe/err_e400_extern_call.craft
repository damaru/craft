// expect: E400 line 10 col 26
// q: Q65
// R6-14 (spec §12.1, §13.3): a call to a foreign function outside `unsafe` is
// E400.
extern "C" {
    fn getpid() -> i32;
}

fn main() -> void {
    const p: i32 = getpid();
}
