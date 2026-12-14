// source: refs/rust/src/llvm-project/clang/test/Sema/arithmetic-fence-builtin.c
// tags: sema cxx
// review: ok
// c-note: upstream is a C++ -verify test for __arithmetic_fence: it is a no-op
// on floating-point, complex and vector operands and an error on integer,
// pointer and struct operands, with arg-count errors and a PPC-only error. The
// SafeC subset has no templates, constexpr, static_assert or complex/vector
// types, so: the #ifndef PPC branch is kept and the PPC branch dropped (the two
// run configurations without -DPPC); the template addT is instantiated by hand
// as add_f32/add_i32; each __arithmetic_fence(e) on a valid operand becomes the
// operand e itself; all the expected-error forms (int operand, pointer,
// struct, wrong arg count, assignment to the global v) are dropped. func keeps
// the boolean comparison, returning i32 0/1 instead of a bool local. main is
// added for the run-mode area.
fn add_f32(a: f32, b: f32) -> f32 {
    return a + b;
}

fn add_i32(a: i32, b: i32) -> i32 {
    return a + b;
}

fn addit(a: i32, b: i32) -> i32 {
    var f: f32 = add_f32(a as f32, b as f32);
    var i: i32 = add_i32(1, 2);
    return (f as i32) + i;
}

fn func(f1: f32, f2: f32, f3: f32) -> i32 {
    if (((f1 == f2) && (f1 == f3)) || (f2 == f3)) {
        return 1;
    }
    return 0;
}

fn main() -> i32 {
    var r: i32 = addit(1, 2);
    r = r + func(1.0, 1.0, 1.0);
    return 0;
}
