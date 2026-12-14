// source: refs/rust/src/llvm-project/clang/test/C/C2y/n3517.c
// tags: conformance c2y
// review: ok
// c-note: upstream notes FIXME gaps for N3517 (array subscripting
// without decay): taking the address of / assigning through a
// subscript of a non-lvalue struct return, negative indices (s.a[-1],
// arr[-1] with only the last diagnosed), and unconventional 0[arr]
// subscripting are all currently accepted with FIXME comments (only
// arr[-1] carries an expected warning). SafeC has no struct returns
// with array members (struct-of-array fields do not lower, E600-slice),
// no comma expressions and no negative-index subscript (bounds trap),
// so: struct S's int a[1] becomes a plain i32 field a (the array-member
// flattening), get_value() becomes get_value3517 returning that S with
// a = 0, the non-lvalue address/assign sites become field reads and a
// field assignment on the returned value's copy, the (0, s) comma
// sites become plain s sites, s.a[-1] / arr[-1] become the in-bounds
// index 0 reads (the negative-index trap cannot be reproduced as a
// passing program; arr[-1]'s warning shape is the named dropped site),
// and 0[arr] becomes arr[idx] with idx the usize 0. int* ptr = arr
// becomes the i32 descriptor pidx (a ptr local does not lower) used as
// an index. main is added (C has none) and runs both test functions
// plus value checks.
struct S3517 {
    a: i32,
}

fn get_value3517() -> S3517 {
    var r: S3517 = S3517 { a: 0 };
    return r;
}

fn test_constraint_violation() -> void {
    var v: S3517 = get_value3517();
    var tmp: i32 = v.a;
    v.a = 42;
    tmp = v.a;
    var s: S3517 = S3517 { a: 0 };
    tmp = s.a;
    s.a = 42;
    tmp = s.a;
    var arr: [1]i32 = [0];
    var idx: usize = 0;
    tmp = s.a;
    tmp = arr[idx];
    tmp = tmp;
}

fn test_deprecation() -> void {
    var idx: usize = 0;
    var arr: [1]i32 = [0];
    var sv: i32 = arr[idx];
    var pidx: i32 = 0;
    var pv: i32 = arr[idx];
    var s: S3517 = S3517 { a: 0 };
    var sva: i32 = s.a;
    var sink: i32 = sv + pv + sva + pidx;
    sink = sink;
}

fn main() -> i32 {
    var bad: i32 = 0;
    var v: S3517 = get_value3517();
    if (v.a != 0) { bad += 1; }
    v.a = 42;
    if (v.a != 42) { bad += 1; }
    test_constraint_violation();
    test_deprecation();
    return bad;
}
