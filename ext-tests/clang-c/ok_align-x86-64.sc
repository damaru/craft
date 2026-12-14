// source: refs/rust/src/llvm-project/clang/test/Sema/align-x86-64.c
// tags: sema
// review: ok
// c-note: upstream expects an error (PR5637): a __attribute__((aligned(16)))
// struct whose natural size (24) is not a multiple of its alignment makes the
// array element size invalid, so the ten2mk192M array is rejected. SafeC has
// no alignment attributes, no build-time sizeof, and cannot lower an array of
// structs (E600), so the aligned attribute is dropped, and the three array
// elements are three named UINT192 values. The struct keeps the three
// unsigned long long words as w0/w1/w2 because a nested array initialiser
// inside a struct literal does not build. The sizeof-based chk1 becomes runtime
// checks of the constant members. This ok_ translation is deliberately
// well formed (the C rejection is not reproduced).
struct UINT192 { w0: c_ulonglong, w1: c_ulonglong, w2: c_ulonglong }

fn main() -> i32 {
    var ten0: UINT192 = UINT192 { w0: 0xcddd6e04c0592104, w1: 0x0fcf80dc33721d53, w2: 0xa7c5ac471b478423 };
    var ten1: UINT192 = UINT192 { w0: 0xcddd6e04c0592104, w1: 0x0fcf80dc33721d53, w2: 0xa7c5ac471b478423 };
    var ten2: UINT192 = UINT192 { w0: 0xcddd6e04c0592104, w1: 0x0fcf80dc33721d53, w2: 0xa7c5ac471b478423 };
    if (ten0.w0 != 0xcddd6e04c0592104 || ten0.w2 != 0xa7c5ac471b478423) { return 1; }
    if (ten1.w1 != 0x0fcf80dc33721d53 || ten2.w2 != 0xa7c5ac471b478423) { return 2; }
    return 0;
}
