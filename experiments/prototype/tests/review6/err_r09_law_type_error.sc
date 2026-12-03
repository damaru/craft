// check-obligations
// expect: law 'a' not checked
// absent: does not hold
// R6-09 (R5-12): a law with a type error prints no verdict; it is reported as not checked
law a over i32 { &x == 0 - x }

fn main(argc: i32, argv: slice(_, ptr u8)) -> i32 {
    return argc - 1;
}
