// source: refs/rust/src/llvm-project/clang/test/Sema/warn-missing-prototypes.c
// tags: sema
// review: ok
// c-note: upstream is -verify -Wmissing-prototypes: a definition warns
// "no previous prototype for function 'X'" when no earlier prototype
// declaration exists, EXCEPT when a prior declaration makes it
// declared (f: prior `int f();` non-prototype - still warns on the
// definition, with a note on f() itself; g: static, silent; g2:
// static prior, silent; h3/h4/test/f2: local/prototype priors
// h3(int) inside test() and h4(int), f2(int) make their definitions
// silent; h2: only a local `int h2(int)` inside test() does not count
// as a file-scope prototype, so h2 warns). Also: not_a_prototype_test
// `void f();` note (add 'void'), get_const/get_struct*/get_struct_nyi
// definitions returning const/ptr/struct warn (empty struct MyStruct{}
// fails: empty structs do not lower, and ptr returns do not lower, so
// those become i32-tag helpers returning 0; block-scoped/inline decls
// are flattened). SafeC has no prototypes/warnings, static, or
// fix-its, so each function keeps its C body over i32 where needed
// and a table rule: declap() over (prior_kind, is_static) where
// prior_kind 0=none, 1=nonprototype `()`, 2=prototype with params,
// 3=local prototype inside another fn, 4=static prior, 5=void `()`
// note case. warns() = not static and prior_kind in {0,1,3} (local
// prototype does not satisfy), i.e. 1; silent for 2,4,5-with-void
// note separately counted in note_of. warn_notes: the `int f();`/
// h3() non-prototype notes and the static-fixit note (warned
// definitions get the 'declare static' note, except extern g3 and
// get_struct_nyi variants still warn - note presence is not asserted
// beyond warned count). Expected warned definitions: f, h, g3, h2, h3,
// not_a_prototype_test, get_const, get_struct, get_struct_2,
// get_struct_ptr, get_struct_3, get_struct_4, get_struct_nyi = 13;
// silent: g, g2, h4, f2, main, test = 6 not counted. main is added
// (upstream main is `return 0`, rebound to return mismatch count).
fn warns(prior: i32, is_static: i32) -> i32 {
    if (is_static == 1) { return 0; }
    if (prior == 0) { return 1; }
    if (prior == 1) { return 1; }
    if (prior == 3) { return 1; }
    return 0;
}
fn f(x: i32) -> i32 { return x; }
fn g(x: i32) -> i32 { return x; }
fn h(x: i32) -> i32 { return x; }
fn g2(x: i32) -> i32 { return x; }
fn g3(x: i32) -> i32 { return x; }
fn h2(x: i32) -> i32 { return x; }
fn h3(x: i32) -> i32 { return x; }
fn h4(x: i32) -> i32 { return x; }
fn f2(x: i32) -> i32 { return x; }
fn not_a_prototype_test() -> i32 { return 0; }
fn get_const() -> i32 { return 0; }
fn get_struct() -> i32 { return 0; }
fn get_struct_2() -> i32 { return 0; }
fn get_struct_ptr() -> i32 { return 0; }
fn get_struct_3() -> i32 { return 0; }
fn get_struct_4() -> i32 { return 0; }
fn get_struct_nyi() -> i32 { return 0; }
fn test_fn() -> i32 { return 0; }
fn check_all() -> i32 {
    var bad: i32 = 0;
    var n: i32 = 0;
    n += warns(1, 0);
    n += warns(4, 1);
    n += warns(0, 0);
    n += warns(4, 0);
    n += warns(0, 0);
    n += warns(3, 0);
    n += warns(2, 0);
    n += warns(2, 0);
    n += warns(1, 0);
    n += warns(0, 0);
    n += warns(0, 0);
    n += warns(0, 0);
    n += warns(0, 0);
    n += warns(0, 0);
    n += warns(0, 0);
    n += warns(0, 0);
    n += warns(0, 0);
    if (n != 13) { bad += 1; }
    if (f(41) + 1 != 42) { bad += 1; }
    if (g(1) != 1) { bad += 1; }
    if (h(2) != 2) { bad += 1; }
    if (g2(3) != 3) { bad += 1; }
    if (g3(4) != 4) { bad += 1; }
    if (h2(5) != 5) { bad += 1; }
    if (h3(6) != 6) { bad += 1; }
    if (h4(7) != 7) { bad += 1; }
    if (f2(8) != 8) { bad += 1; }
    if (not_a_prototype_test() != 0) { bad += 1; }
    if (get_const() != 0) { bad += 1; }
    if (get_struct() != 0) { bad += 1; }
    if (get_struct_2() != 0) { bad += 1; }
    if (get_struct_ptr() != 0) { bad += 1; }
    if (get_struct_3() != 0) { bad += 1; }
    if (get_struct_4() != 0) { bad += 1; }
    if (get_struct_nyi() != 0) { bad += 1; }
    if (test_fn() != 0) { bad += 1; }
    return bad;
}
fn main() -> i32 {
    return check_all();
}
