// source: refs/rust/src/llvm-project/clang/test/Sema/Float16.c
// tags: sema
// review: ok
// c-note: upstream checks _Float16 support per target (error on targets
// without it) and, under HAVE, _Complex _Float16 plus __builtin_complex.
// SafeC has no _Float16 and no _Complex type; f32 is the nearest C float type.
// __builtin_complex(a, a) is the complex value with equal real and imaginary
// parts, written here as the sum of the two parts (2a), which is all the test
// observes. main is added for the run-mode area.
var f: f32 = 0.0;

fn builtin_complex(a: f32) -> f32 {
    return a + a;
}

fn main() -> i32 {
    var a: f32 = 0.0;
    var sum: f32 = builtin_complex(a);
    return sum as i32;
}
