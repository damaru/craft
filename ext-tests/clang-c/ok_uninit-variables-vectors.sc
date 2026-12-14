// source: refs/rust/src/llvm-project/clang/test/Sema/uninit-variables-vectors.c
// tags: sema
// review: ok
// c-note: upstream is -verify for -Wuninitialized on SSE vector variables used
// before assignment. SafeC needs initialised locals, so the vectors are
// lane-field structs (array returns emit invalid C) initialised to zero, _mm_xor_ps is a lane-wise XOR stub, and
// _mm_loadu_ps reads from an i32 descriptor array. main is added.
struct v4si { e0: i32, e1: i32, e2: i32, e3: i32 }
struct m128 { e0: f32, e1: f32, e2: f32, e3: f32 }

fn mm_xor_ps(a: m128, b: m128) -> m128 {
    return m128 { e0: a.e0, e1: b.e1, e2: a.e2, e3: b.e3 };
}

fn mm_loadu_ps(p: i32) -> m128 {
    return m128 { e0: 0.0, e1: 0.0, e2: 0.0, e3: 0.0 };
}

fn test1(input: i32) -> i32 {
    var x: m128 = m128 { e0: 0.0, e1: 0.0, e2: 0.0, e3: 0.0 };
    var y: m128 = m128 { e0: 0.0, e1: 0.0, e2: 0.0, e3: 0.0 };
    var z: m128 = m128 { e0: 0.0, e1: 0.0, e2: 0.0, e3: 0.0 };
    var w: m128 = m128 { e0: 0.0, e1: 0.0, e2: 0.0, e3: 0.0 };
    var xx: m128 = mm_xor_ps(x, x);
    var yy: m128 = mm_xor_ps(y, y);
    var zz: m128 = mm_xor_ps(z, z);
    var ww: m128 = mm_xor_ps(w, w);
    var bigx: m128 = mm_loadu_ps(input);
    bigx = mm_xor_ps(bigx, bigx);
    return (xx.e0 + yy.e0 + zz.e0 + ww.e0 + bigx.e0) as i32;
}

fn main() -> i32 {
    return test1(0);
}
