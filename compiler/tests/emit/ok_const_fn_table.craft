// exit: 0
// Regression for ISS-718 (SIR const_static_decl): file-scope const function-pointer table.

fn f1() -> i32 { return 10; }
fn f2() -> i32 { return 32; }

const TBL: [2](() -> i32) = [f1, f2];

fn main() -> i32 {
    if TBL[0]() + TBL[1]() == 42 { return 0; }
    return 1;
}
