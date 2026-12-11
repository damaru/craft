// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/pr60570.c
// tags: portable needs-cpp
// c-note: dg-do preprocess; only the taken #if branches survive:
// c-note: "#if 1 int i;" (#elif 1/0 never evaluated),
// c-note: "#if 1 int j;" (#elif with no expression never evaluated),
// c-note: "#if 0 #elif 1/0" is a dg-error (division by zero, no int k),
// c-note: "#if 0 #elif" is a dg-error (no expression, no int n),
// c-note: "#if 1 #if 1 int l;" (nested #elif 1/0 never evaluated),
// c-note: "#if 1 #if 1 int l;" again (#elif with no expression),
// c-note: "#if 1 #if 0 #elif 1/0" is a dg-error (division by zero),
// c-note: "#if 1 #if 0 #elif" is a dg-error (no expression).
// c-note: The error branches produce no tokens, so only i, j, l remain.
var i: c_int = 0;
var j: c_int = 0;
var l: c_int = 0;
fn main() -> i32 {
    return 0;
}
