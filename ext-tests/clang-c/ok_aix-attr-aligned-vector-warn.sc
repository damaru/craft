// source: refs/rust/src/llvm-project/clang/test/Sema/PowerPC/aix-attr-aligned-vector-warn.c
// tags: sema powerpc
// review: fixed E401 migration: 1 access wrapped in the statement form `unsafe { ... }`; var global `TypedefedGlobal` kept mutable
// c-note: upstream warns that `aligned(8)` is less than the 16-byte minimum of
// `vector int`, and that passing an 8-byte-aligned local to `escape` may be an
// unaligned access. SafeC has no vector types and no alignment attributes, so
// `vector int` (four 32-bit elements) becomes a four-field struct and the
// alignment attributes are dropped. `escape` takes the value instead of a
// pointer because the emitter cannot lower pointer dereferences yet. The two
// tentative definitions of the global `V` collapse to one. main is added for
// run mode and checks the values that survive.
struct UnderAlignedVI { x: i32, y: i32, z: i32, w: i32 }

var TypedefedGlobal: UnderAlignedVI;

fn escape(v: UnderAlignedVI) -> i32 {
    return v.x;
}

fn localTypedefed() -> i32 {
    var TypedefedLocal: UnderAlignedVI = UnderAlignedVI { x: 1, y: 2, z: 3, w: 4 };
    return escape(TypedefedLocal);
}

fn main() -> i32 {
    unsafe { if (TypedefedGlobal.w != 0) { return 1;  }}
    if (localTypedefed() != 1) { return 2; }
    return 0;
}
