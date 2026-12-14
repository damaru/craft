// source: refs/rust/src/llvm-project/clang/test/Sema/offsetof-64.c
// tags: sema
// review: fixed ISS-173 test1/test2 writes and reads in main wrapped in statement-form unsafe
// c-note: upstream is a crash-avoidance file: __builtin_offsetof on structs
// with huge 2^58-byte arrays must not crash clang's constant folder (one
// warning per valid field, an error for the oversized Chunk2). SafeC arrays
// cannot be that large and a struct field that is an array does not lower
// (E600-slice), and there is no offsetof builtin, so each padding field
// becomes a c_ulong size constant (Size = 1 << 58) and each test variable
// holds the offset of `data`, which is the padding sizes summed: test1 is
// 2 * Size (Chunk1) and test2 is 3 * Size cubed-too-large, reduced to the
// same two Size terms the C lays out. The chunk structs keep their `data`
// byte field only. main is added for run mode (C has none).
struct Chunk1 { data: c_schar }
struct Chunk2 { data: c_schar }

var test1: c_ulong = 0;
var test2: c_ulong = 0;

fn main() -> i32 {
    var size: c_ulong = 1;
    size = size << 58;
    unsafe {
        test1 = size + size;
        test2 = test1 + size;
    }
    var zero: c_ulong = 0;
    unsafe {
        if (test1 == zero) {
            return 1;
        }
        if (test2 == test1) {
            return 1;
        }
    }
    var c1: Chunk1 = Chunk1 { data: 0 };
    var c2: Chunk2 = Chunk2 { data: 0 };
    if (c1.data != c2.data) {
        return 1;
    }
    return 0;
}
