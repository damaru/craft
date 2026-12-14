// source: refs/rust/src/llvm-project/clang/test/Sema/varargs_unreachable.c
// tags: sema
// review: ok
// c-note: expected-no-diagnostics upstream (x86_64): the macro
// VA_ARG_RDAR12322000(Marker, TYPE) picks via sizeof(TYPE) <
// sizeof(UINTN_RDAR12322000) between (TYPE)__builtin_va_arg(Marker,
// UINTN_RDAR12322000) and (TYPE)__builtin_va_arg(Marker, TYPE), and
// test_VA_ARG_RDAR12322000 instantiates it with short in unreachable code.
// SafeC has no preprocessor, no va_list, no __builtin_va_arg and no sizeof on
// this path (sizeof is E600-slice), so the macro is resolved by hand:
// UINTN_RDAR12322000 (unsigned long long) becomes code 1, short becomes
// code 2, sizeof(short)=2 < sizeof(unsigned long long)=8 is true (1!=0), so
// the taken arm is va_arg(Marker, 1) cast to short-as-i32; the untaken
// va_arg(Marker, TYPE) arm is kept as va_arg(marker, 2) in the else branch
// made well formed. va_list becomes i32, __builtin_va_arg becomes stub
// va_arg(lst,ty)->lst+ty, and test_keeps its (i32)->i32 shape returning
// va_arg(marker,1). main added for run mode (C test has none) and returns
// bad==0 iff test_(5) returns 6.
fn va_arg(lst: i32, ty: i32) -> i32 {
    return lst + ty;
}

fn test_VA_ARG_RDAR12322000(marker: i32) -> i32 {
    var r: i32 = 0;
    if (1 == 1) {
        r = va_arg(marker, 1);
    } else {
        r = va_arg(marker, 2);
    }
    return r;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (test_VA_ARG_RDAR12322000(5) != 6) { bad += 1; }
    return bad;
}
