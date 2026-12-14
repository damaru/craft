// source: refs/rust/src/llvm-project/clang/test/Sema/c2x-maybe_unused-errors.c
// tags: sema c2x
// review: ok
// c-note: upstream is -verify: S3's [[maybe_unused("Wrong")]] is the
// expected-error "'maybe_unused' cannot have an argument list", and the
// int a[10] [[maybe_unused]] local in func is the expected-error
// "'maybe_unused' attribute cannot be applied to types". SafeC has no
// [[]] attributes, so both error cases are made well formed keeping the
// shape: S3 becomes the plain struct (the doubled list on S2 also
// collapses to plain), and func's array local becomes a plain [10]i32
// accumulate-and-return local (array locals lower; summing a[0] keeps
// the shape observable). main is added (C test has none) and checks
// the kept shapes.
struct S1 {
    a: i32
}

struct S2 {
    a: i32
}

struct S3 {
    a: i32
}

fn func() -> i32 {
    var a: [10]i32 = [0, ..];
    a[0] = 7;
    return a[0] + a[9];
}

fn main() -> i32 {
    var bad: i32 = 0;
    var s1v: S1 = S1 { a: 1 };
    var s2v: S2 = S2 { a: 2 };
    var s3v: S3 = S3 { a: 3 };
    if (s1v.a + s2v.a + s3v.a != 6) { bad += 1; }
    if (func() != 7) { bad += 1; }
    return bad;
}
