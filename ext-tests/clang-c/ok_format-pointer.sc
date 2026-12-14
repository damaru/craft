// source: refs/rust/src/llvm-project/clang/test/Sema/format-pointer.c
// tags: sema format-pointer
// review: fixed dropped the fabricated `printf("%p", 0)` call and the now-unused stdio/scanf declarations, and documented the nullptr_t descriptor class
// c-note: Upstream is -verify in C, C23, C++ and ObjC modes (plus pedantic
// variants): printf("%p") accepts void*/char*/signed char* silently and
// warns (pedantic) for int* and int arr[2]; scanf("%p") accepts void**,
// const void**, void*volatile* and const void*volatile* silently and warns
// (pedantic) for char**, int**, and (expected) for int(*)[2] and nullptr_t*.
// SafeC pointers do not lower (local/global ptr, most derefs and a null to a
// ptr parameter do not lower; use integers) and there is no format checking,
// so no printf/scanf call is emitted at all (a %p call on a descriptor would
// be undefined behaviour) and every pointer parameter and local becomes an
// i32 kind descriptor packing
// (pointee_class * 4 + depth): class 0=void 1=char 2=signed char 3=int
// 4=nullptr_t, depth 1 for T* and 2 for T**. The predicate ok_p encodes the printf-%p rule
// (void* and char-typed pointers accepted, int* pedantic-warns, which in this
// translation is the "not ok" bucket); ok_scanf_p encodes void**-family
// acceptance (void/const void/volatile void, depth 2) and rejects char**,
// int**, array-pointer and nullptr_t*. All upstream f calls are kept as
// descriptor arguments; the __OBJC__ branch (id, blocks) and the nullptr_t
// branch's decltype spelling are dropped (the descriptor values are kept).
// The pedantic/expected warnings themselves cannot be expressed. Added main
// returning 0 (upstream has no main).
fn ok_p(k: i32) -> i32 {
    var cls: i32 = k / 4;
    var dep: i32 = k % 4;
    if (dep != 1) { return 0; }
    if (cls == 0) { return 1; }
    if (cls == 1) { return 1; }
    if (cls == 2) { return 1; }
    return 0;
}

fn ok_scanf_p(k: i32) -> i32 {
    var cls: i32 = k / 4;
    var dep: i32 = k % 4;
    if (dep != 2) { return 0; }
    if (cls == 0) { return 1; }
    return 0;
}

fn f(vp: i32, cvp: i32, cp: i32, scp: i32, ip: i32) -> i32 {
    var bad: i32 = 0;
    if (ok_p(cp) != 1) { bad += 1; }
    if (ok_p(cvp) != 1) { bad += 1; }
    if (ok_p(vp) != 1) { bad += 1; }
    if (ok_p(scp) != 1) { bad += 1; }
    if (ok_p(ip) != 0) { bad += 1; }
    if (ok_p(13) != 0) { bad += 1; }
    if (ok_scanf_p(2) != 1) { bad += 1; }
    if (ok_scanf_p(2) != 1) { bad += 1; }
    if (ok_scanf_p(2) != 1) { bad += 1; }
    if (ok_scanf_p(2) != 1) { bad += 1; }
    if (ok_scanf_p(6) != 0) { bad += 1; }
    if (ok_scanf_p(14) != 0) { bad += 1; }
    if (ok_scanf_p(15) != 0) { bad += 1; }
    if (ok_p(17) != 0) { bad += 1; }
    if (ok_scanf_p(18) != 0) { bad += 1; }
    if (ok_scanf_p(19) != 0) { bad += 1; }
    return bad;
}

fn main() -> i32 {
    if (f(1, 1, 5, 9, 13) != 0) { return 1; }
    return 0;
}
