// expect: shift count is out of range for the operand width
// counter: 8
// R6-10 (Q35): a shift count not below the width traps in a law; the input is the counterexample
law s over u8 { (x << x) >= 0 }

fn main(argc: i32, argv: slice(_, ptr u8)) -> i32 {
    return argc - 1;
}
