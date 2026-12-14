// source: refs/rust/src/llvm-project/clang/test/Sema/warn-main-return-type.c
// tags: sema
// review: ok
// c-note: upstream is a -verify FileCheck file: a first `int main`
// (note "previous definition is here"), then void / double /
// const float / fptr-returning / function-returning redeclarations
// of main, each expecting "conflicting types for 'main'" (error),
// the warning "return type of 'main' is not 'int'" and the fix-it
// note "change return type to 'int'" - the redeclared mains one by
// one have the wrong return type. SafeC cannot declare main six
// times (upstream expects errors, so the ok_ file is made well
// formed keeping the shape: only the first sound `int main` below
// is real, and each later C main becomes a distinct bad_main_N
// helper whose return-type tag is fed to classify). Tags: 0=int,
// 1=void, 2=double, 3=const float, 4=fptr (function pointer),
// 5=function-returning (`void *(*main)(int)`). classify(tag,
// prev_int) returns a packed count: conflicting-types error iff a
// previous int main exists and tag != 0... encoded as warn*10+err
// style fields via separate helpers: warn_of(tag) is 1 iff tag != 0,
// err_of(tag) is 1 iff tag != 0 (conflicting with int main; the
// first definition itself is clean). The fptr typedef `void *(*fptr)
// (int)` and the cast `(fptr)0` returns have no SafeC form (return
// type function-pointer does not lower) so those helpers return the
// i32 tag 0 instead of a pointer. main is NOT added: the upstream
// first definition is the program entry, rebound to call the
// classifier over N=1..5 and return the mismatch count - that is
// main calling check_all, keeping one real main. The C++ run is
// dropped (no C++ in SafeC).
fn warn_of(tag: i32) -> i32 {
    if (tag != 0) { return 1; }
    return 0;
}
fn err_of(tag: i32) -> i32 {
    if (tag != 0) { return 1; }
    return 0;
}
fn bad_main_1() -> i32 { return 1; }
fn bad_main_2() -> i32 { return 2; }
fn bad_main_3() -> i32 { return 3; }
fn bad_main_4() -> i32 { return 4; }
fn bad_main_5() -> i32 { return 5; }
fn check_all() -> i32 {
    var bad: i32 = 0;
    var t: i32 = bad_main_1();
    if (warn_of(t) != 1) { bad += 1; }
    if (err_of(t) != 1) { bad += 1; }
    t = bad_main_2();
    if (warn_of(t) != 1) { bad += 1; }
    if (err_of(t) != 1) { bad += 1; }
    t = bad_main_3();
    if (warn_of(t) != 1) { bad += 1; }
    if (err_of(t) != 1) { bad += 1; }
    t = bad_main_4();
    if (warn_of(t) != 1) { bad += 1; }
    if (err_of(t) != 1) { bad += 1; }
    t = bad_main_5();
    if (warn_of(t) != 1) { bad += 1; }
    if (err_of(t) != 1) { bad += 1; }
    if (warn_of(0) != 0) { bad += 1; }
    if (err_of(0) != 0) { bad += 1; }
    return bad;
}
fn main() -> i32 {
    return check_all();
}
