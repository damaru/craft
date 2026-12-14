// source: refs/rust/src/llvm-project/clang/test/Sema/va_arg_x86_32.c
// tags: sema x86
// review: ok
// c-note: upstream expects two errors in a(): __builtin_va_arg((char*)0, int)
// "expression is not assignable" and __builtin_va_arg((void*){0}, int) "first
// argument to 'va_arg' is of type 'void *'". SafeC has no va_list, no
// __builtin_va_arg and no pointer/array arguments that lower, so va_list
// becomes i32 and va_arg a stub fn va_arg(lst, ty) -> i32 keeping the two
// call shapes as descriptors: (char*)0 becomes lst 0 (ty char*/int encoded
// 1), (void*){0} becomes lst 0 with ty void encoded 2, both made well formed
// and summed. fn main added for run mode (C test has none), returning the
// summed stub result (0+1)+(0+2)=3 so main returns bad==0.
fn va_arg(lst: i32, ty: i32) -> i32 {
    return lst + ty;
}

fn a() -> i32 {
    var r: i32 = 0;
    r += va_arg(0, 1);
    r += va_arg(0, 2);
    return r;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (a() != 3) { bad += 1; }
    return bad;
}
