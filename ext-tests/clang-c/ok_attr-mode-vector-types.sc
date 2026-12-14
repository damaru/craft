// source: refs/rust/src/llvm-project/clang/test/Sema/attr-mode-vector-types.c
// tags: sema
// review: ok
// c-note: Upstream (-triple x86_64) accepts mode(+vector_size) typedefs
// vec_t1..vec_t6 (byte/QI/SI/DI/SF/DF, plus XF vec_t7) and the
// deprecated vector-mode spellings v8qi (V8QI) and v4sf (V4SF), and
// rejects QC (unknown mode + kind mismatch), HC/XC on _Complex float
// (invalid vector element), SC/DC (kind mismatch, no vector base) and
// V3QI (unknown mode). SafeC has no mode/vector_size attributes, so the
// rule is encoded as vec_mode_class(kind) -> 0 ok, 1 deprecated-ok,
// 2 error, where kind is 0 vec_t1..7 forms, 1 v8qi/v4sf deprecated
// forms, 2 QC, 3 HC/XC complex, 4 SC/DC, 5 V3QI. The accepted typedefs
// become fixed arrays of the element type and the deprecated ones plain
// arrays (vector typedefs lower as arrays; no elements are computed
// on). main added (upstream is -fsyntax-only -verify).
type vec_t1 = [256]c_char;
type vec_t3 = [64]i32;
type vec_t5 = [64]f32;
type v8qi_t = [8]c_char;
type v4sf_t = [4]f32;

fn vec_mode_class(kind: i32) -> i32 {
    if (kind == 0) { return 0; }
    if (kind == 1) { return 1; }
    return 2;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (vec_mode_class(0) != 0) { bad += 1; }
    if (vec_mode_class(1) != 1) { bad += 1; }
    if (vec_mode_class(1) != 1) { bad += 1; }
    if (vec_mode_class(2) != 2) { bad += 1; }
    if (vec_mode_class(3) != 2) { bad += 1; }
    if (vec_mode_class(4) != 2) { bad += 1; }
    if (vec_mode_class(3) != 2) { bad += 1; }
    if (vec_mode_class(5) != 2) { bad += 1; }
    var v: vec_t3 = [0, ..];
    v[0] = 7;
    var w: v4sf_t = [0.0, ..];
    w[3] = 1.0;
    if (w[3] != 1.0) { bad += 1; }
    return bad;
}
