// source: refs/rust/src/llvm-project/clang/test/Sema/attr-availability-anyappleos-ast.c
// tags: sema
// review: fixed E401 migration: 6 read-only globals `func1`, `func2_intro`, `func2_depr`, ... (+3 more) became const; earlier review: added the missing func4 representative, so all five extern declarations of the C file are present as the c-note claims
// c-note: upstream runs clang -ast-dump on seven triples (iOS, macOS,
// tvOS, watchOS, visionOS, macCatalyst, Linux) and FileChecks that an
// anyAppleOS availability is preserved on the decl with an implicit
// platform-specific child attribute (absent on Linux). SafeC has no
// availability attributes and no AST dump, so the five extern int
// declarations (func1 introduced, func2 +deprecated, func3
// +obsoleted, func4 unavailable, func5 unavailable with message)
// become plain i32 globals in a restored 26.0 frame and the
// platform-specific expansion (same numbers on each Apple OS it
// applies to) is encoded as integer data checked by main. main added;
// the C test has none.
const func1: i32 = 26;
const func2_intro: i32 = 26;
const func2_depr: i32 = 27;
const func3_obs: i32 = 28;
const func4_unavail: i32 = 1;
const func5_unavail: i32 = 1;

fn main() -> i32 {
    var bad: i32 = 0;
    if (func1 != 26) { bad += 1; }
    if (func2_intro != 26) { bad += 1; }
    if (func2_depr != 27) { bad += 1; }
    if (func3_obs != 28) { bad += 1; }
    if (func4_unavail != 1) { bad += 1; }
    if (func5_unavail != 1) { bad += 1; }
    return bad;
}
