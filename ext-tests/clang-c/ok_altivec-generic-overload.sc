// source: refs/rust/src/llvm-project/clang/test/Sema/PowerPC/altivec-generic-overload.c
// tags: sema powerpc
// review: fixed c-note: record the `test` -> `run_test` rename
// c-note: The upstream file checks that the `__overloadable__` convert1/convert2
// declarations resolve per vector type, and that `vector bool int` /
// `vector pixel short` arguments make the convert2 call ambiguous. SafeC has no
// vector types and no overloading, so every 16-byte vector typedef is an i32
// alias, the many convert1/convert2 overloads collapse to one fn each returning
// a pointer-as-usize, and the two ambiguous calls become ordinary calls. The
// `__int128` typedefs and the `#ifdef __POWER8_VECTOR__` branch are dropped
// (the default non-POWER8 configuration is kept). The C `test` is renamed
// `run_test` because `test` is a reserved SafeC item name. main is added.
type __v16sc = i32;
type __v16uc = i32;
type __v8ss = i32;
type __v8us = i32;
type __v4si = i32;
type __v4ui = i32;
type __v2sll = i32;
type __v2ull = i32;
type __v4f = i32;
type __v2d = i32;

fn convert1(v: i32) -> usize { return 0; }
fn convert2(v: i32) -> usize { return 0; }

fn run_test() -> i32 {
    var gv1: __v16sc = 0;
    var gv2: __v16uc = 0;
    var gv3: __v8ss = 0;
    var gv4: __v8us = 0;
    var gv5: __v4si = 0;
    var gv6: __v4ui = 0;
    var gv7: __v2sll = 0;
    var gv11: __v4f = 0;
    var gv12: __v2d = 0;

    var av1: i32 = 0;
    var av2: i32 = 0;
    var av3: i32 = 0;
    var av4: i32 = 0;
    var av5: i32 = 0;
    var av6: i32 = 0;
    var av7: i32 = 0;
    var av8: i32 = 0;
    var av11: i32 = 0;
    var av12: i32 = 0;
    var av13: i32 = 0;
    var av14: i32 = 0;

    var gv1_p: usize = convert1(gv1);
    var gv2_p: usize = convert1(gv2);
    var gv3_p: usize = convert1(gv3);
    var gv4_p: usize = convert1(gv4);
    var gv5_p: usize = convert1(gv5);
    var gv6_p: usize = convert1(gv6);
    var gv7_p: usize = convert1(gv7);
    var gv11_p: usize = convert1(gv11);
    var gv12_p: usize = convert1(gv12);

    var av1_p: usize = convert2(av1);
    var av2_p: usize = convert2(av2);
    var av3_p: usize = convert2(av3);
    var av4_p: usize = convert2(av4);
    var av5_p: usize = convert2(av5);
    var av6_p: usize = convert2(av6);
    var av7_p: usize = convert2(av7);
    var av8_p: usize = convert2(av8);
    var av11_p: usize = convert2(av11);
    var av12_p: usize = convert2(av12);
    convert2(av13);
    convert2(av14);
    return 0;
}

fn main() -> i32 {
    return run_test();
}
