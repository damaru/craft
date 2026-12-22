// expect: E324 line 6
// q: Q150
const G: i32 = 1;
fn get_ref() -> ref(static, i32) { return &G; }
struct Bad {
    x: typeof(get_ref()),
}
