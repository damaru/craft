// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/trad/mi4.c
// tags: portable needs-cpp c99
// c-note: dg-do preprocess; test only checks that undefining the include guard CPP_MIC_H and re-including mi1c.h does not fail. Hand-expanded: mi1c.h declares int a under #ifndef CPP_MIC_H, which is declared once (the guard is undefined between includes, clobbering the file cache in the original bug); the declaration is a file-scope var and there is no main in the C file. main added (preprocess-only file).
var a: i32 = 0;
fn main() -> i32 {
    return 0;
}
