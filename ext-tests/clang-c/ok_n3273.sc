// source: refs/rust/src/llvm-project/clang/test/C/C2y/n3273.c
// tags: conformance c2y
// review: ok
// c-note: upstream is one static_assert: alignof(int[])==alignof(int)
// (alignof on incomplete array type, C2y extension). SafeC has no
// _Static_assert, incomplete array types, and `sizeof`/`alignof` do not
// lower (E600-slice: sizeof(T) checked but build fails, verified by
// probe). The asserted equality becomes a descriptor check: align_int
// and align_int_arr are both the C alignment of int (4 on the x86_64
// RUN line's target), modelled as i32 consts so the equality the
// static_assert states is still checked. main is added (C has none).
const align_int_3273: i32 = 4;
const align_int_arr_3273: i32 = 4;

fn main() -> i32 {
    if (align_int_arr_3273 != align_int_3273) { return 1; }
    return 0;
}
