// source: refs/rust/src/llvm-project/clang/test/Parser/c-namespace.c
// tags: parser
// review: ok
// c-note: upstream checks that a struct tag XXX and an ordinary identifier XXX
// coexist in C's separate namespaces inside bla1. SafeC has one namespace and
// no block-scoped type (E399), so struct XXX becomes a file-scope struct with
// a dummy i32 field (empty structs fail) and the local int XXX becomes
// xxx_val. main is added (C test has none) and checks the dummy field.
struct XXX {
    dummy: i32
}

fn bla1() -> i32 {
    var xxx_val: i32 = 7;
    var sv: XXX = XXX { dummy: 3 };
    return xxx_val + sv.dummy;
}

fn main() -> i32 {
    if (bla1() != 10) { return 1; }
    return 0;
}
