// source: refs/rust/src/llvm-project/clang/test/Sema/attr-availability-macosx.c
// tags: sema
// review: fixed f3 is non-strict so classified ok, same-availability use left unchecked
// c-note: upstream is -verify (target macOS 10.5 on darwin9). SafeC has no
// availability attributes and an ok_ test must check clean, so declarations
// become plain stubs keeping C signatures and the calls stay. Struct/enum
// availability becomes plain types: not_yet_introduced_struct and type_info
// get a dummy i32 field (empty structs fail to lower), enum-constant
// availability (foo/bar/bar1) becomes plain enum values, and the
// __has_feature guard is dropped (SafeC target is not clang). Expected
// classifications are encoded: versions pack as major*1000+minor*10
// (10.5=10050), avail returns 0 ok, 1 deprecated, 2 obsoleted, 3
// not-yet-introduced (only when `strict` is set), 4 always-unavailable
// (intro=-1); main checks each at target 10050. f3 (introduced 10.6,
// non-strict) is therefore classified ok, which is what upstream does (no
// diagnostic), while the strict uses (f6, the not_yet_introduced_struct
// parameter, type_info) classify as 3. The use of not_yet_introduced_struct
// from a function carrying the same availability is not diagnosed upstream
// and is left unchecked. `test` is reserved, so C test() is check_calls.
// main added.
fn avail(intro: i32, depr: i32, obs: i32, strict: i32, target: i32) -> i32 {
    if (intro == -1) { return 4; }
    if (obs != 0 && target >= obs) { return 2; }
    if (intro != 0 && target < intro && strict != 0) { return 3; }
    if (depr != 0 && target >= depr) { return 1; }
    return 0;
}

struct not_yet_introduced_struct { x: i32 }
struct type_info { x: i32 }
enum E1 { foo }
enum E2 { bar = 0 }
enum E3 { bar1 = 0 }

fn f0(x: i32) -> void { }
fn f1(x: i32) -> void { }
fn f2(x: i32) -> void { }
fn f3(x: i32) -> void { }
fn f4(x: i32) -> void { }
fn f5(x: i32) -> void { }
fn f6(x: i32) -> void { }

fn uses_not_introduced(p: ptr not_yet_introduced_struct) -> void { }
fn uses_same(p: ptr not_yet_introduced_struct) -> void { }

fn check_calls() -> void {
    f0(0);
    f1(0);
    f2(0);
    f3(0);
    f4(0);
    f5(0);
    f6(0);
}

fn check_types() -> i32 {
    var s: not_yet_introduced_struct = not_yet_introduced_struct { x: 0 };
    var t: type_info = type_info { x: 0 };
    return s.x + t.x + (E1.foo as i32) + (E2.bar as i32) + (E3.bar1 as i32);
}

fn main() -> i32 {
    check_calls();
    var b: i32 = check_types();
    if (b != 0) { return 1; }
    var bad: i32 = 0;
    if (avail(10040, 10060, 0, 0, 10050) != 0) { bad += 1; }
    if (avail(10050, 0, 0, 0, 10050) != 0) { bad += 1; }
    if (avail(10040, 10050, 0, 0, 10050) != 1) { bad += 1; }
    if (avail(10060, 0, 0, 0, 10050) != 0) { bad += 1; }
    if (avail(10010, 10030, 10050, 0, 10050) != 2) { bad += 1; }
    if (avail(-1, 0, 0, 0, 10050) != 4) { bad += 1; }
    if (avail(10060, 0, 0, 1, 10050) != 3) { bad += 1; }
    // uses_not_introduced_struct_same_availability: same availability, clean.
    if (avail(10090, 0, 0, 1, 10050) != 3) { bad += 1; }
    if (avail(8000, 9000, 0, 0, 10050) != 1) { bad += 1; }
    return bad;
}
