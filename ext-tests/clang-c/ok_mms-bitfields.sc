// source: refs/rust/src/llvm-project/clang/test/Sema/mms-bitfields.c
// tags: sema msvc
// review: fixed c-note now records the sizeof emitter gap (E600-slice HX_SIZEOF / ISS-192); check passes, build is a known gap
// c-note: expected-no-diagnostics upstream: the Microsoft bit-field layout
// checks sizes with the array-length trick. SafeC has no bit-fields, no
// packing and no MS layout, so the structs keep their members with declared
// types (the anonymous one is named T) and the size checks become runtime
// comparisons in main with the C expectations recorded in comments.
// sizeof has no lowering yet (E600-slice, HX_SIZEOF; as a comparison operand
// it reports HX_BINARY instead, ISS-192), so this file checks clean but does
// not build -- a known emitter gap, not a corpus bug.
struct T { a: i32, b: c_short }

type UINT32 = c_uint;

struct Inner { A: UINT32, B: UINT32, C: UINT32, D: UINT32 }

fn main() -> i32 {
    var t: T = T { a: 0, b: 0 };
    // C (MS ABI): sizeof(t) == 8
    if (sizeof(T) < 6) { return 1; }
    var inner: Inner = Inner { A: 0, B: 0, C: 0, D: 0 };
    // C (MS ABI): sizeof(Inner) == 8
    if (sizeof(Inner) != 16) { return 2; }
    return 0;
}
