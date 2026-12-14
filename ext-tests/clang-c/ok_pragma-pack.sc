// source: refs/rust/src/llvm-project/clang/test/Parser/pragma-pack.c
// tags: parser pragma-pack
// review: ok
// c-note: upstream is -verify parser diagnostics for malformed
// `#pragma pack` spellings (missing '(', unknown actions, trailing commas,
// missing ')', _Pragma forms), the valid push/pop/8 forms being quiet, plus
// PR13580 (struct S with char a[3] and a nested pragma-pack(1) struct T)
// and PR28094 (struct defined between _Pragma push/pop). SafeC has no
// preprocessor pragmas, so every pragma is dropped and the malformed forms
// are recorded here only (an ok_ file must check clean). The valid argument
// shapes become i32 descriptors counted in main (push, pop, push+8,
// push+i, push+i+8 = 5 valid sequences). S keeps its shape with the array
// flattened to lane fields a0/a1/a2 (a struct field that is an array fails
// E600-slice), nested struct named ST with field d; PR28094 kept as PR28094
// struct. main is added for run mode (upstream is -fsyntax-only).
struct ST { b: c_char, c: i32 }

struct S { a0: c_char, a1: c_char, a2: c_char, d: ST, e: i32 }

struct PR28094 { a: i32 }

fn main() -> i32 {
    var bad: i32 = 0;
    var valid: [5]i32 = [1, 1, 8, 9, 17];
    var n: i32 = 0;
    for (var i: i32 = 0; i < 5; i += 1) {
        n += 1;
    }
    if (n != 5) { bad += 1; }
    if (valid[2] != 8) { bad += 1; }
    var s: S = S { a0: 0, a1: 0, a2: 0, d: ST { b: 0, c: 0 }, e: 0 };
    if (s.a2 != 0) { bad += 1; }
    if (s.d.c != 0) { bad += 1; }
    var p: PR28094 = PR28094 { a: 7 };
    if (p.a != 7) { bad += 1; }
    return bad;
}
