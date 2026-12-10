// expect: E302 line 6 col 5
// expect: E303 line 6 col 5
// Same source as err_e303_duplicate.sc, asserting only the code and
// position the compiler reports today.
fn f(x: i32) -> i32 {
    match x {
        1 => { return 10; }
        1 => { return 20; }
    };
    return 1;
}
