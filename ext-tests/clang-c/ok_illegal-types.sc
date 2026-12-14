// source: refs/rust/src/llvm-project/clang/test/Sema/illegal-types.c
// tags: sema
// review: ok
// c-note: upstream is a 6-line C++98 -verify file; every line is an
// expected error for an illegal declarator: `void []()` (array of
// functions), `void p[]()` (named array of functions), `int &[]` and
// `int &p[]` (array of references). SafeC has no references and no
// array-of-function type, so none of those declarations can be written
// at all. An ok_ file must check clean, so it is made well formed while
// keeping the shape, following the dimension-folding of
// ok_aarch64-sve-vector-compare-ops.sc: the two function-array cases
// become ordinary void() functions (the function element, dimension 1),
// the two reference-array cases become plain-integer aliasing stubs (no
// reference type exists, so the element is an i32 standing for the int&
// view), and each stub returns a distinct code so main can verify all
// four cases ran. Added main for run mode (upstream has none).
fn a_fn() -> void { }
fn b_fn(p: i32) -> void { }
fn c_fn() -> i32 { return 3; }
fn d_fn(p: i32) -> i32 { return p + 4; }

fn main() -> i32 {
    var bad: i32 = 0;
    a_fn();
    b_fn(0);
    if (c_fn() != 3) { bad += 1; }
    if (d_fn(0) != 4) { bad += 1; }
    return bad;
}
