// An untaken `when` branch is not resolved: the names in it do not exist and
// the branch does not contribute an item, so nothing reports E200.
when (false) {
    const A: i32 = nope;
    const B: i32 = also_nope + 1;
}
const X: i32 = 1;
fn main() -> i32 { return X; }
