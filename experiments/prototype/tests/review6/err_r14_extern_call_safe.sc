// expect: outside an unsafe block
// R6-14 (spec 12.1, 13.3): a call to a foreign function outside unsafe is an error
extern {
    fn getpid() -> i32;
}

fn main() -> void {
    const p: i32 = getpid();
}
