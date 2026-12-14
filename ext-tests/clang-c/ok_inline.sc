// source: refs/rust/src/llvm-project/clang/test/Sema/inline.c
// tags: sema inline c2y
// review: fixed dropped the invented `staticVar = 7` (upstream never writes it), so staticVar/a_var -> const; staticStruct stays var (ISS-181) read in unsafe
// c-note: folded to representative stubs with dimensions in this note:
// upstream (-verify) is an inline/static linkage matrix in two phases
// (INCLUDE header phase and main-file phase, both kept here merged):
// staticVar/staticFunction/staticStruct, inline useStatic and useStaticFromExtern
// (expected-warning: static used in externally-linked inline), static
// inline useStaticFromStatic (no warning), useStaticInlineFromExtern
// (calling inline helper, no warning), constFunction with __attribute__((const))
// + useConst, illegal inline placements in main phase (inline int a,
// typedef inline int b, int d(inline int a) -- all expected-error, kept
// well-formed as a plain i32 global, a plain type alias, and a plain
// i32-param prototype fn), useStaticMainFile (no warning in main file),
// pragma-diagnostic-gated useStaticAgain, defineStaticVar/
// defineStaticVarInExtern with static locals (const ok / non-const warning
// in plain inline), and line-marker variants useStaticMainFileInLineMarker/
// useStaticMainFileAfterLineMarker. SafeC has no inline keyword, no
// static storage, no attributes/pragmas, and no #include/line markers:
// static globals become plain var items, staticFunction becomes a plain
// fn, the anonymous staticStruct becomes a named struct with an i32
// field, all inline functions become plain fns, static locals become
// ordinary locals (defineStaticVar keeps x=0 and a mutable y=0), the
// illegal inline placements become well-formed items, header/main phases
// merge (both useStatic* shapes kept distinct by name), and pragma/line-
// marker sections collapse to the same functions. main added (C has
// none) exercising every function and checking returns.
struct static_struct_t {
    x: i32
}

const staticVar: i32 = 0;
var staticStruct: static_struct_t = static_struct_t { x: 0 };

type b_alias = i32;

const a_var: i32 = 0;

fn staticFunction() -> void {
}

fn constFunction() -> i32 {
    return 0;
}

fn d(a: i32) -> i32 {
    return a;
}

fn useStatic() -> i32 {
    staticFunction();
    var sx: i32 = 0;
    unsafe { sx = staticStruct.x; }
    sx = sx;
    return staticVar;
}

fn useStaticFromExtern() -> i32 {
    staticFunction();
    return staticVar;
}

fn useStaticFromStatic() -> i32 {
    staticFunction();
    return staticVar;
}

fn useStaticInlineFromExtern() -> i32 {
    return useStaticFromStatic();
}

fn useConst() -> i32 {
    return constFunction();
}

fn useStaticMainFile() -> i32 {
    staticFunction();
    return staticVar;
}

fn useStaticAgain() -> i32 {
    staticFunction();
    return staticVar;
}

fn defineStaticVar() -> i32 {
    const x: i32 = 0;
    var y: i32 = 0;
    return x + y;
}

fn defineStaticVarInExtern() -> i32 {
    const x: i32 = 0;
    var y: i32 = 0;
    return x + y;
}

fn useStaticMainFileInLineMarker() -> i32 {
    staticFunction();
    return staticVar;
}

fn useStaticMainFileAfterLineMarker() -> i32 {
    staticFunction();
    return staticVar;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (useStatic() != 0) { bad += 1; }
    if (useStaticFromExtern() != 0) { bad += 1; }
    if (useStaticFromStatic() != 0) { bad += 1; }
    if (useStaticInlineFromExtern() != 0) { bad += 1; }
    if (useConst() != 0) { bad += 1; }
    if (useStaticMainFile() != 0) { bad += 1; }
    if (useStaticAgain() != 0) { bad += 1; }
    if (defineStaticVar() != 0) { bad += 1; }
    if (defineStaticVarInExtern() != 0) { bad += 1; }
    if (useStaticMainFileInLineMarker() != 0) { bad += 1; }
    if (useStaticMainFileAfterLineMarker() != 0) { bad += 1; }
    if (d(3) != 3) { bad += 1; }
    return bad + a_var;
}
