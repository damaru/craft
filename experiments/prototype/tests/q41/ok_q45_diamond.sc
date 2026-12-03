// Q45 (R6-07): a diamond: main includes lib and lib2, and lib2 includes lib
include("sub/lib.sc");
include("sub/lib2.sc");

fn main() -> void {
    const n: i32 = helper() + other();
}
