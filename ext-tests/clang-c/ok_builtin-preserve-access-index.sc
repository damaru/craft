// source: refs/rust/src/llvm-project/clang/test/Sema/builtin-preserve-access-index.c
// tags: sema
// review: ok
// c-note: upstream is -fsyntax-only -verify (x86_64-pc-linux-gnu, DWARF v4).
// SafeC has no __builtin_preserve_access_index, no const/volatile pointer
// qualifiers and no ptr parameters that lower, so the builtin becomes two
// identity stub fns: preserve_int(x) -> i32 and preserve_ptr(p) -> i32, and
// every `T *` becomes an i32 handle. Kept well-formed: valid2 (access index on
// an integer), valid5 (plain int*), valid6 (the const-volatile case, with the
// qualifiers dropped), and valid7/8/9 modelled on a struct s value: valid7
// reads b through a local copy, valid8 sums a + b, valid9 becomes two plain
// assignments (the statement expression has no SafeC form). Dropped as
// expected-error/warning upstream and normalised away: invalid1's extra
// argument (kept as a one-argument call), invalid3's const-discarding return
// warning (dropped; the call itself came from a ptr parameter), and invalid4's
// const-volatile warning (dropped). main is added and calls each valid
// function once; it returns 0 and exits 0.
fn preserve_int(x: i32) -> i32 { return x; }

fn preserve_ptr(p: i32) -> i32 { return p; }

struct s { a: i32, b: i32 }

fn invalid1(arg: i32) -> i32 { return preserve_ptr(arg); }

fn valid2() -> i32 { return preserve_int(1); }

fn valid5(arg: i32) -> i32 { return preserve_ptr(arg); }

fn valid6(arg: i32) -> i32 { return preserve_int(arg); }

fn valid7(arg: s) -> i32 {
    var v: s = arg;
    return preserve_int(v.b);
}

fn valid8(arg: s) -> i32 {
    return preserve_int(arg.a + arg.b);
}

fn valid9(arg: s) -> i32 {
    var v: s = arg;
    v.a = 2;
    v.b = 3;
    return preserve_int(v.a + v.b);
}

fn main() -> i32 {
    if (invalid1(0) != 0) { return 1; }
    if (valid2() != 1) { return 1; }
    if (valid5(0) != 0) { return 1; }
    if (valid6(0) != 0) { return 1; }
    var v: s = s { a: 1, b: 2 };
    if (valid7(v) != 2) { return 1; }
    if (valid8(v) != 3) { return 1; }
    if (valid9(v) != 5) { return 1; }
    return 0;
}
