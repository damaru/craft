// source: refs/rust/src/llvm-project/clang/test/Sema/pragma-ms_struct.c
// tags: sema ms-extensions
// review: fixed the c-note claims main asserts the dropped sizeof(PackOddity)==40 check; it cannot
// c-note: upstream is -verify -fms-extensions -fsyntax-only for x86_64-darwin9:
// `#pragma ms_struct on/off/reset`, a bare `#pragma ms_struct` and
// `#pragma ms_struct on top of spaghetti` carry expected-warnings (incorrect
// use / extra tokens - ignored); the ms_struct attribute on a struct field,
// on an enum variable and via __declspec are expected-warnings. SafeC has no
// preprocessor pragmas and no ms_struct/declspec attributes, so every pragma
// and attribute is dropped and the declarations are kept in shape: struct foo
// with a/b/c (char becomes c_char), the anonymous bit-field struct becomes a
// named S_t1 whose bit-fields become full unsigned long fields (bf_1, bf_2,
// the zero-width field dropped), struct S keeps d (double attribute dropped)
// plus bf_1/bf_2, the anonymous enum becomes enum E_ms with implicit
// discriminants A=0 B=1 C=2 (explicit enum discriminants are dropped by the
// emitter, so implicit order is used), Foo keeps pv/l (`void *pv` becomes an
// i32 field: a ptr field does not lower reliably and the field is never
// dereferenced), PackOddity keeps pv1/foo/fInited/pv2 with the same field
// reshaping. The `static int arr[sizeof(PackOddity) == 40 ? 1 : -1]` check
// is dropped: no sizeof form lowers (E600-slice), so the upstream expected
// size 40 is recorded here only and cannot be asserted at run time. struct
// PackOddity keeps the same field order (Foo nested), so its SafeC layout is
// not the ms_struct one. `__declspec(ms_struct)` on the empty
// struct bad cannot be kept (empty structs fail), so bad becomes a one-field
// struct bad { marker: i32 }. main is added for run mode (upstream is
// -fsyntax-only) and instantiates each type and checks the fields it sets.
struct foo { a: i32, b: i32, c: c_char }

struct S_t1 { bf_1: c_ulong, bf_2: c_ulong }

struct S { d: f64, bf_1: c_ulong, bf_2: c_ulong }

enum E_ms { A, B, C }

struct Foo { pv: i32, l: i32 }

struct PackOddity { pv1: i32, foo: Foo, fInited: i32, pv2: i32 }

struct bad { marker: i32 }

fn main() -> i32 {
    var bad_count: i32 = 0;
    var vfoo: foo = foo { a: 1, b: 2, c: 65 };
    var t1: S_t1 = S_t1 { bf_1: 1, bf_2: 2 };
    var s: S = S { d: 3.0, bf_1: 4, bf_2: 5 };
    var e: E_ms = E_ms.A;
    var f: Foo = Foo { pv: 0, l: 9 };
    var po: PackOddity = PackOddity { pv1: 0, foo: f, fInited: 1, pv2: 0 };
    var b: bad = bad { marker: 0 };
    if (vfoo.b != 2) { bad_count += 1; }
    if (t1.bf_2 != 2) { bad_count += 1; }
    if (s.bf_1 != 4) { bad_count += 1; }
    if ((e as i32) != 0) { bad_count += 1; }
    if (po.foo.l != 9) { bad_count += 1; }
    if (b.marker != 0) { bad_count += 1; }
    return bad_count;
}
