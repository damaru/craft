// source: refs/rust/src/llvm-project/clang/test/Sema/aarch64-sve-lax-vector-conversions.c
// tags: sema aarch64
// review: ok
// c-note: upstream runs three times; with -flax-vector-conversions=all there are
// no diagnostics and all the cross-type assignments are accepted. That is the
// configuration translated here. SafeC has no scalable vector types, so each
// 16-element vector type is represented by a one-field struct (V16i / V16f) and
// the fixed and SVE forms of the same element kind share one struct; the
// assignments then become ordinary struct assignments, which is exactly what
// lax=all permits. main is added for run mode.
struct V16i {
    v: i32,
}

struct V16f {
    v: f32,
}

fn sve_allowed_with_integer_lax_conversions() -> void {
    var fi32: V16i = V16i { v: 0 };
    var si64: V16i = V16i { v: 0 };

    fi32 = si64;
    si64 = fi32;
}

fn sve_allowed_with_all_lax_conversions() -> void {
    var ff32: V16f = V16f { v: 0.0 };
    var sf64: V16f = V16f { v: 0.0 };

    ff32 = sf64;
    sf64 = ff32;
}

fn gnu_allowed_with_integer_lax_conversions() -> void {
    var fi32: V16i = V16i { v: 0 };
    var si64: V16i = V16i { v: 0 };

    fi32 = si64;
    si64 = fi32;
}

fn gnu_allowed_with_all_lax_conversions() -> void {
    var ff32: V16f = V16f { v: 0.0 };
    var sf64: V16f = V16f { v: 0.0 };

    ff32 = sf64;
    sf64 = ff32;
}

fn main() -> i32 {
    sve_allowed_with_integer_lax_conversions();
    sve_allowed_with_all_lax_conversions();
    gnu_allowed_with_integer_lax_conversions();
    gnu_allowed_with_all_lax_conversions();
    return 0;
}
