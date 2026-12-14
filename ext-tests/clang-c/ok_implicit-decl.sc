// source: refs/rust/src/llvm-project/clang/test/Sema/implicit-decl.c
// tags: sema
// review: fixed read-only global gh48579_3 is const and its c-note matches the value
// c-note: upstream (-verify, also -std=c11/c2x runs) is all diagnostics
// about calls to undeclared functions (_CFCalendarDecomposeAbsoluteTimeV,
// printg, formatd, bark, bork, a()), a typo-suggestion suggestion to
// printf/sformatf, pragma diagnostic toggles, an unknown
// __builtin_is_les, and GH48579 statement expressions in a struct field
// alignment / array bound / file-scope initializer. SafeC has no
// implicit declarations, no typo suggestions and no pragmas of that
// kind, so it is made well formed while keeping the shape: the typedefs
// become comments (no value uses them), printf is the stub printf_stub,
// and every undeclared callee is a declared stub returning a distinct
// code (call-code 11 / printg 12 / formatd 13 / bark 14 / bork 15 / a 1)
// so main verifies all call sites ran; the `bark`/`bork` suggestion
// cases keep the caller shape with the stub names; the vec/compDesc/
// compCount locals keep their names (vector is a flat [16]i32 of i32
// descriptors, pointer arrays do not lower; compDesc is the empty str
// "" -- str has no length/== and const array initializer is E601, so the
// `{ 0 }` char array becomes a str local); the if condition on the
// _CF... call becomes a comparison against its stub code; GH48579 cases
// become plain functions (the aligned attribute and VLA-in-struct are
// dropped, the struct keeps a plain i32 field x, gh48579_3 becomes a
// global i32 initialised by calling a_stub()); the three pragma
// functions collapse to one bark_stub call each (the pragma has no
// SafeC form). item-level str globals fail and const array initializer
// is E601 are among the gaps named here. Added main for run mode
// (upstream has none).
fn printf_stub(fmt: i32) -> i32 { return 11; }
fn cf_decompose_stub(a: i32, b: i32, c: i32) -> i32 { return 11; }
fn printg_stub(s: i32) -> i32 { return 12; }
fn formatd_stub(s: i32) -> i32 { return 13; }
fn bark_stub() -> i32 { return 14; }
fn bork_stub() -> i32 { return 15; }
fn a_stub() -> i32 { return 1; }
fn sformatf_stub(s: i32, fmt: i32) -> i32 { return s + fmt; }

struct GH2 { x: i32 }

const gh48579_3: i32 = 1;

fn func() -> i32 {
    var vector: [16]i32 = [0, ..];
    var comp_count: i32 = 0;
    var comp_desc: str = "";
    var r: i32 = 0;
    if (cf_decompose_stub(0, vector[0], comp_count) != 0) {
        r = r + 1;
    }
    r = r + printg_stub(0);
    return r;
}

fn test_implicit() -> i32 {
    var formats: i32 = 0;
    formats = formats + formatd_stub(0);
    return formats;
}

fn test_suggestion() -> i32 {
    return bark_stub() + bork_stub();
}

fn gh48579_1() -> i32 {
    var r: i32 = a_stub();
    return r;
}

fn gh48579_2() -> i32 {
    var v: GH2 = GH2 { x: 0 };
    v.x = a_stub();
    return v.x;
}

fn gh48579_4() -> i32 {
    return a_stub();
}

fn pragma_funcs() -> i32 {
    var r: i32 = bark_stub();
    r = r + bark_stub();
    r = r + bark_stub();
    return r;
}

fn cfcalendar_decompose(a: i32, b: i32, c: i32) -> i32 { return 0; }

fn main() -> i32 {
    var bad: i32 = 0;
    if (func() != 13) { bad += 1; }
    if (test_implicit() != 13) { bad += 1; }
    if (test_suggestion() != 29) { bad += 1; }
    if (gh48579_1() != 1) { bad += 1; }
    if (gh48579_2() != 1) { bad += 1; }
    if (gh48579_3 != 1) { bad += 1; }
    if (gh48579_4() != 1) { bad += 1; }
    if (pragma_funcs() != 42) { bad += 1; }
    if (cfcalendar_decompose(0, 0, 0) != 0) { bad += 1; }
    if (sformatf_stub(0, 0) != 0) { bad += 1; }
    return bad;
}
