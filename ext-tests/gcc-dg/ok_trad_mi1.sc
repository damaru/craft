// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/trad/mi1.c
// tags: portable needs-cpp c99
// c-note: dg-do compile with -H -traditional-cpp; test only checks the redundant-include optimization (each header read once). Hand-expanded: mi1c.h declares a under guard CPP_MIC_H, mi1nd.h declares c under !defined CPP_MIND_H, mi1ndp.h declares d under !defined(CPP_MINDP_H), and mi1x.h defines main to wibble only under #ifndef MIX_H (whose guard MIX_H is defined before the first include, so that block is dead). The tentative int declarations are file-scope vars; main returns a+c+d.
var a: i32 = 0;
var c: i32 = 0;
var d: i32 = 0;
fn main() -> i32 {
    return a + c + d;
}
