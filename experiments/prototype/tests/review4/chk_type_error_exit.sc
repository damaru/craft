// expect: type error
// R4-08 (main.c): a type error with --check-obligations is exit 1, not a silent success
fn main() -> void {
    const x: i32 = true;
}
