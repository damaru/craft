// source: refs/rust/src/llvm-project/clang/test/C/C11/n1311.c
// tags: conformance c11
// review: fixed x became const and the u.i read moved into a statement-form unsafe block (E401)
// c-note: upstream is FileCheck-only: static int x and anonymous static
// union { void *vp; float f; int i; } u must emit zeroinitializer globals,
// and main returns x + u.i. SafeC: `void *` members do not lower (local/
// global ptr and null to a ptr param do not lower; use integers), so vp
// becomes an i32 descriptor field (zero = null). The anonymous union is
// named U1311. Static zero-initialised globals become item-level var = 0 /
// union construction with i: 0 (the zeroinitializer). The C main body is
// kept; its return is the sum, which is 0.
union U1311 {
    vp: i32,
    f: f32,
    i: i32,
}

const x: i32 = 0;
var u: U1311 = U1311 { i: 0 };

fn main() -> i32 {
    var sum: i32 = 0;
    unsafe { sum = x + u.i; }
    return sum;
}
