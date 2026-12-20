// exit: 0
// Regression for ISS-670: runtime str == literal comparison lowers cleanly.

fn main() -> i32 {
    const s: str(static) = "i32";
    if s == "i32" && !(s == "u32") {
        return 0;
    }
    return 1;
}
