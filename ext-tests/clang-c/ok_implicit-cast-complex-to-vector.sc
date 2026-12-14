// source: refs/rust/src/llvm-project/clang/test/Sema/implicit-cast-complex-to-vector.c
// tags: sema
// review: ok
// c-note: upstream (-verify=c and a C++ run) is one case: a
// __vector_size__(64) char typedef V, a _Complex double x and a V y, and
// `V z = x + y;` which is an expected error (implicit conversion from
// '_Complex double' to incompatible vector type). SafeC has no vector
// types and no complex types, so per the
// ok_aarch64-sve-vector-compare-ops.sc folding both become i32
// descriptors (the complex value as its real part, the vector as a lane
// count 64 packed in an i32); `x + y` is the well-formed integer addition
// of the descriptors, z = 64, instead of the error. The C++ -verify run
// has no SafeC counterpart and is dropped. Added main for run mode
// (upstream has none).
fn implicit_cast_complex_to_vector() -> i32 {
    var x: i32 = 0;
    var y: i32 = 64;
    var z: i32 = x + y;
    return z;
}

fn main() -> i32 {
    if (implicit_cast_complex_to_vector() != 64) { return 1; }
    return 0;
}
