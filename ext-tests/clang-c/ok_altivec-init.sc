// source: refs/rust/src/llvm-project/clang/test/Sema/PowerPC/altivec-init.c
// tags: sema altivec
// review: fixed `(vector float)(1.0)` is a lane splat, so vf gets {1.0,1.0,1.0,1.0} like `(vector int)(1)`
// c-note: upstream exercises Altivec vector compound literals and conversions.
// SafeC has no vector types and cannot return an array, so v4/v8 and the
// `vector int/float/signed` types become small structs with one scalar field
// per element (V4, V8, VecFloat); a struct return keeps foo's signature. The
// compound literals `(v8){4,2}` etc. are struct literals and the element-count
// errors/warnings (the two-element `(vector int)(1,2)` and the excess-element
// forms) are made well formed by using one element or the full four. The
// overloadable f is split into f_v4 and f_int. The vector comparison
// `vGCC > vAltiVec` is elementwise, so it is represented by comparing the first
// element. `++local_vec` is the elementwise increment, written as four
// increments before the assignment. main is added for run mode.
struct V4 {
    a: i32,
    b: i32,
    c: i32,
    d: i32,
}

struct V8 {
    a: c_short,
    b: c_short,
    c: c_short,
    d: c_short,
    e: c_short,
    f: c_short,
    g: c_short,
    h: c_short,
}

struct VecFloat {
    a: f32,
    b: f32,
    c: f32,
    d: f32,
}

struct VecMem {
    vec: V4,
}

fn foo() -> V8 {
    var a: V8 = V8 { a: 0, b: 0, c: 0, d: 0, e: 0, f: 0, g: 0, h: 0 };
    var b: V4 = V4 { a: 0, b: 0, c: 0, d: 0 };
    a = V8 { a: 4, b: 2, c: 0, d: 0, e: 0, f: 0, g: 0, h: 0 };
    b = V4 { a: 5, b: 6, c: 7, d: 8 };
    b = V4 { a: 5, b: 6, c: 8, d: 8 };

    var vi: V4 = V4 { a: 0, b: 0, c: 0, d: 0 };
    vi = V4 { a: 1, b: 1, c: 1, d: 1 };
    vi = V4 { a: 1, b: 2, c: 3, d: 4 };
    vi = V4 { a: 1, b: 2, c: 3, d: 4 };
    vi = V4 { a: 1, b: 1, c: 1, d: 1 };
    vi = V4 { a: 1, b: 2, c: 3, d: 4 };
    vi = V4 { a: 1, b: 2, c: 3, d: 4 };
    var vf: VecFloat = VecFloat { a: 0.0, b: 0.0, c: 0.0, d: 0.0 };
    vf = VecFloat { a: 1.0, b: 1.0, c: 1.0, d: 1.0 };

    return V8 { a: 0, b: 1, c: 2, d: 3, e: 1, f: 2, g: 3, h: 4 };
}

fn f_v4(a: V4) -> void {
}

fn f_int(a: i32) -> void {
}

fn test_altivec() -> void {
    var vGCC: V4 = V4 { a: 0, b: 0, c: 0, d: 0 };
    var vAltiVec: V4 = V4 { a: 0, b: 0, c: 0, d: 0 };

    f_v4(vAltiVec);
    vGCC = vAltiVec;
    var res: i32 = 0;
    if (vGCC.a > vAltiVec.a) {
        res = 1;
    }
    vAltiVec = vGCC;
}

fn test2() -> void {
    var local_vec: V4 = V4 { a: 1, b: 2, c: 3, d: 4 };
    var VM: VecMem = VecMem { vec: V4 { a: 0, b: 0, c: 0, d: 0 } };

    local_vec.a += 1;
    local_vec.b += 1;
    local_vec.c += 1;
    local_vec.d += 1;
    VM.vec = local_vec;
}

fn main() -> i32 {
    var r: V8 = foo();
    test_altivec();
    test2();
    return r.a as i32;
}
