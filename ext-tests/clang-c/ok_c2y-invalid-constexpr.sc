// source: refs/rust/src/llvm-project/clang/test/Sema/c2y-invalid-constexpr.c
// tags: sema c23
// review: fixed the a_gh read through a local in an unsafe block (ISS-173
// gates a var-global read; `const a_gh` is E601 for a struct literal)
// c-note: upstream is 11 lines: a self-referential member GH140887() inside struct GH140887 (expected incomplete-type/member errors) plus `constexpr struct GH140887 a;` with no initializer (expected error). An ok_ file must be well formed, so the self-member arm is dropped and the struct keeps a dummy i32 field, and the uninitialized constexpr becomes an initialized var a_gh = {0} (no constexpr specifier in SafeC; a plain var is the well-formed shape; `const` with a struct literal is E601, so the read goes through a local inside `unsafe`, which ISS-173 requires for a var global; the statement form is used because
// `unsafe { expr }` is E600-slice (ISS-182) and `const` + struct literal is
// E601, ISS-181). main added (none upstream).
struct GH140887 { dummy: i32 }

var a_gh: GH140887 = GH140887 { dummy: 0 };

fn main() -> i32 {
    var bad: i32 = 0;
    var gd: i32 = 0;
    unsafe { gd = a_gh.dummy; }
    if (gd != 0) { bad += 1; }
    var v: GH140887 = GH140887 { dummy: 0 };
    if (v.dummy != 0) { bad += 1; }
    return bad;
}
