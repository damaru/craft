// q: Q79
// Forward `goto` inside `unsafe` lowers cleanly (spec/language.md §8.6).
fn main() -> i32 {
    var x: i32 = 1;
    unsafe {
        goto done;
        x = 99;
    }
done:
    return x - 1;
}
