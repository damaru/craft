// source: refs/rust/src/llvm-project/clang/test/Sema/pragma-clang-section.c
// tags: sema
// review: fixed E401: the never-written globals `x` and `a` became `const`
// c-note: upstream exercises `#pragma clang section` kind names, missing
// `=` signs, cross-kind name conflicts, and conflicts between section
// pragmas and `__attribute__((section(...)))` declarations (expected
// errors/notes throughout), ending with `int a;` and the declarations
// `x`, `y`, `z`. SafeC has no section pragmas or section attributes, so
// they are all dropped and the four declarations are kept in order as
// consts: `x` and `a` are never written (tentative definitions, 0), `y`
// and `z` keep their values 10 and 11. An ok_ test cannot keep the
// expected errors. main is added for the run-mode area.
const x: i32 = 0;

const y: i32 = 10;

const z: i32 = 11;

const a: i32 = 0;

fn main() -> i32 {
    return x + y + z + a - 21;
}
