// expect: expected 'fn' in an extern block
// R6-14 (spec 13.3): an extern block holds function declarations only
extern {
    const x: i32 = 1;
}

fn main() -> void {
}
