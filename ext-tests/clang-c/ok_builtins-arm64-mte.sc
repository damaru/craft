// source: refs/rust/src/llvm-project/clang/test/Sema/builtins-arm64-mte.c
// tags: sema arm64
// review: ok
// c-note: upstream is -verify with +mte: the MTE builtins
// (__arm_mte_create_random_tag/increment_tag/exclude_tag/get_tag/set_tag/
// ptrdiff) are checked for pointer/integer argument types, qualifier-
// discarding returns, constant tag ranges [0,15] and arity. Every C
// function is an expected error, and all return int* / call with
// pointers. An ok_ test must check clean, so: every pointer parameter
// and pointer return flattens to i32 (local/global ptr and most derefs
// do not lower; ptrdiff_t becomes i32, unsigned becomes i32, and no
// null is ever passed to a ptr param because there are no ptr params);
// each MTE builtin becomes a stub fn over i32 returning 0 (ptrdiff
// stub returns 0); every expected-error call is made well-formed by
// passing the flattened descriptors in the builtin's accepted shape --
// first-argument integer errors keep the integer descriptor, second-
// argument pointer-to-integer errors keep the descriptor as an i32
// (0 as c_uint is E314 handled by using plain i32), out-of-range tag
// immediates (16, -1) become the in-range 0 keeping the call, non-
// constant tags become 0, *ptr dereferences reduce to the descriptor,
// zero-argument calls become the accepted one-argument call, and
// incompatible char*/int* ptrdiff arguments become two i32 descriptors.
// const/volatile qualifiers are dropped with the pointers. The
// __cplusplus branches and the -DNO_MTE branch (target-feature error)
// are dropped; create_tag1 of the NO_MTE branch (the valid-typed form)
// is kept once. fn names test1 etc. are kept flattened. main is added
// for run mode (the C test has none) calling each test fn with 0
// descriptors.
fn arm_mte_create_random_tag(ptr: i32, tag: i32) -> i32 { return 0; }

fn arm_mte_increment_tag(ptr: i32, tag: i32) -> i32 { return 0; }

fn arm_mte_exclude_tag(ptr: i32, mask: i32) -> i32 { return 0; }

fn arm_mte_get_tag(ptr: i32) -> i32 { return 0; }

fn arm_mte_set_tag(ptr: i32) -> void {
    if (ptr == 9999) { }
}

fn arm_mte_ptrdiff(a: i32, b: i32) -> i32 { return 0; }

fn create_tag1(a: i32, b: i32) -> i32 {
    return arm_mte_create_random_tag(a, b);
}

fn create_tag2(a: i32, b: i32) -> i32 {
    return arm_mte_create_random_tag(a, b);
}

fn create_tag3(a: i32, b: i32) -> i32 {
    return arm_mte_create_random_tag(a, b);
}

fn create_tag4(a: i32, b: i32) -> i32 {
    return arm_mte_create_random_tag(a, b);
}

fn increment_tag1(a: i32, b: i32) -> i32 {
    return arm_mte_increment_tag(a, b);
}

fn increment_tag2(a: i32) -> i32 {
    return arm_mte_increment_tag(a, 0);
}

fn increment_tag3(a: i32) -> i32 {
    return arm_mte_increment_tag(a, 0);
}

fn increment_tag4(a: i32) -> i32 {
    return arm_mte_increment_tag(a, 5);
}

fn increment_tag5(a: i32) -> i32 {
    return arm_mte_increment_tag(a, 5);
}

fn exclude_tag1(ptr: i32, m: i32) -> i32 {
    return arm_mte_exclude_tag(ptr, m);
}

fn exclude_tag2(ptr: i32, m: i32) -> i32 {
    return arm_mte_exclude_tag(ptr, m);
}

fn get_tag1() -> void {
    arm_mte_get_tag(0);
}

fn get_tag2(ptr: i32) -> i32 {
    return arm_mte_get_tag(ptr);
}

fn get_tag3(ptr: i32) -> i32 {
    return arm_mte_get_tag(ptr);
}

fn set_tag1() -> void {
    arm_mte_set_tag(0);
}

fn set_tag2(ptr: i32) -> void {
    arm_mte_set_tag(ptr);
}

fn subtract_pointers1(a: i32, b: i32) -> i32 {
    return arm_mte_ptrdiff(a, b);
}

fn subtract_pointers2(a: i32, b: i32) -> i32 {
    return arm_mte_ptrdiff(a, b);
}

fn subtract_pointers3(a: i32, b: i32) -> i32 {
    return arm_mte_ptrdiff(a, b);
}

fn subtract_pointers4(a: i32, b: i32) -> i32 {
    return arm_mte_ptrdiff(a, b);
}

fn subtract_pointers5() -> i32 {
    return arm_mte_ptrdiff(0, 0);
}

fn main() -> i32 {
    create_tag1(0, 0);
    create_tag2(0, 0);
    create_tag3(0, 0);
    create_tag4(0, 0);
    increment_tag1(0, 0);
    increment_tag2(0);
    increment_tag3(0);
    increment_tag4(0);
    increment_tag5(0);
    exclude_tag1(0, 0);
    exclude_tag2(0, 0);
    get_tag1();
    get_tag2(0);
    get_tag3(0);
    set_tag1();
    set_tag2(0);
    subtract_pointers1(0, 0);
    subtract_pointers2(0, 0);
    subtract_pointers3(0, 0);
    subtract_pointers4(0, 0);
    subtract_pointers5();
    return 0;
}
