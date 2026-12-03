// expect: floating-point operations are not supported by the law evaluator
// R6-10: a float literal in a law is evaluated (f64 or f32) or reported clearly; never "integer literal"
law fl over i64 { 1.5 > 0.0 }

fn main(argc: i32, argv: slice(_, ptr u8)) -> i32 {
    return argc - 1;
}
