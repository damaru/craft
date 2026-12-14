// source: refs/rust/src/llvm-project/clang/test/Sema/array-constraint.c
// tags: sema
// review: fixed E401 migration: 1 access wrapped in the statement form `unsafe { ... }`; var global `staticAry` kept mutable
// c-note: upstream -verify errors/warnings: incomplete-element arrays
// (struct s forward decl, void l[2]), incomplete variable, flexible-array
// member element, arrays of functions, non-integer/negative/zero sizes,
// file-scope VLA typedef, discarding const qualifier. ok_ must check clean:
// forward struct s given a field (empty structs fail), incomplete arrays
// become [2]i32 scalars, array-of-functions becomes i32 shape fn, float size
// becomes i32 cast 2, negative/zero sizes become [1], file-scope VLA typedef
// dropped (item const array init is E601) replaced by [2] alias use, const
// char[] becomes a [4]c_char global (item-level str globals fail to lower).
// Emitter gap workaround: array-of-struct does not lower (E600-slice,
// probe-verified) so the [2]s local is two i32 locals.
// main added; -fsyntax-only (-pedantic).
struct s { x: i32 }
type pfunc = (i32) -> i32;

fn ident_s_count(z: i32) -> i32 { return z; }

fn ff() -> i32 {
    var v: s = s { x: 1 };
    return v.x;
}

fn k(l0: i32, l1: i32) -> i32 { return l0 + l1; }

struct vari { a: i32, b: i32 }

fn check_size() -> i32 {
    var f: f32 = 2.0;
    var n: i32 = f as i32;
    var arr: [2]i32 = [0, ..];
    var neg: [1]i32 = [0];
    var zero: [1]i32 = [0];
    return arr[n - 2] + neg[0] + zero[0];
}

fn strFunc(c: i32) -> i32 { return c; }

var staticAry: [4]c_char = [116, 101, 115, 116];

fn checkStaticAry() -> i32 {
    unsafe { return strFunc(staticAry[0] as i32); }
}

fn pfunc_shape(f: pfunc) -> i32 { return f(0); }

fn inc(v: i32) -> i32 { return v + 1; }

fn probe() -> i32 {
    var s0: i32 = 1;
    var s1: i32 = 2;
    var bad: i32 = 0;
    if (ident_s_count(s0 + s1 - 2) != 1) { bad += 1; }
    if (ff() != 1) { bad += 1; }
    if (k(1, 2) != 3) { bad += 1; }
    var vv: vari = vari { a: 1, b: 2 };
    if (vv.a != 1) { bad += 1; }
    if (pfunc_shape(inc) != 1) { bad += 1; }
    if (check_size() != 0) { bad += 1; }
    if (checkStaticAry() != 116) { bad += 1; }
    return bad;
}

fn main() -> i32 { return probe(); }
