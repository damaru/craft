// source: refs/rust/src/llvm-project/clang/test/Sema/predefined-function.c
// tags: sema
// review: fixed enum Test now keeps the upstream discriminant A=-1 and main uses it; stale c-note name funk_test corrected to funk_enum
// c-note: upstream checks conflicting-types diagnostics for old-style
// declarations: `funk` declared with two different parameter types (int format
// vs enum Test), a block-scope `eli` conflicting with the file-scope float
// prototype, and `bar`/`foobar`/`wibble` defined once with () and again with a
// prototype/with a different return type. SafeC has no unprototyped declarations
// and no conflicting redeclarations, so each name gets exactly one well-formed
// definition -- the file-scope one in upstream -- and the conflicting
// redeclaration is dropped, per the rule that an error-expecting ok_ file stays
// well formed while keeping the shape (all names and the eli(b) call survive).
// funk keeps its first (int) parameter type; the enum Test parameter case is
// represented by the enum type existing (upstream value A=-1 kept) and funk_enum taking it. eli/b/foo/
// bar/foobar/wibble return their upstream values (1 in b, 0 in foo's body);
// main is added (C had none) and checks the agreeing pairs.
enum Test { A = -1 }

fn funk(format: i32) -> i32 {
    return format;
}

fn funk_enum(x: Test) -> i32 {
    if (x == Test.A) { return 0; }
    return 1;
}

fn eli(bv: i32) -> i32 {
    return bv;
}

fn b(c: i32) -> i32 {
    return 1;
}

fn foo() -> i32 {
    var r: i32 = eli(b(0));
    return r - 1;
}

fn bar(i: i32) -> i32 {
    return i;
}

fn foobar(x: i32) -> i32 {
    return x;
}

fn wibble() -> i32 {
    return 0;
}

fn main() -> i32 {
    if (b(0) != 1) { return 1; }
    if (foo() != 0) { return 2; }
    if (bar(5) != 5) { return 3; }
    if (foobar(7) != 7) { return 4; }
    if (wibble() != 0) { return 5; }
    if (funk(9) != 9) { return 6; }
    if (funk_enum(Test.A) != 0) { return 7; }
    return 0;
}
