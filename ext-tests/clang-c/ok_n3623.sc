// source: refs/rust/src/llvm-project/clang/test/C/C2y/n3623.c
// tags: conformance c2y gnu2y darwin msc
// review: ok
// c-note: upstream is -verify over 17 mutually exclusive
// `#if defined(...)` configurations validating which main signatures
// are accepted (STD1 int main(void), STD2 int main(int,char*[]),
// GNU void/variadic/extra-argument forms, Darwin 4-argument form,
// MS wmain forms) and which are invalid (inline/4-arg in c2y/float
// return/_Noreturn/static main). A SafeC file can hold only one
// main, so the kept configuration is STD1 exactly: fn main() -> i32
// with an empty body expressed as returning 0, which is also the base
// run-mode main. Every other accepted signature keeps its shape as
// a named i32-returning fn with plain i32 parameters (char**/arrays
// of pointers have no lowering as parameters here, wchar_t does not
// exist, const on a return type and variadic main have no form):
// main_std2 (1,2), main_gnu1 (0), main_gnu3 (0), main_gnu4 (1,2),
// main_gnu5 (1,2), main_gnu6 (1,2), main_gnu7 (1), main_darwin1
// (1,2,3,4), wmain_ms1 (1,2), wmain_ms2 (1,2,3); the invalid
// configurations are made well formed keeping their shape as
// main_invalid1_ret (float return kept as f32, name changed so it
// does not collide with main) and the inline/static/_Noreturn
// spellings are dropped. Each shape fn returns its parameter count
// so main can check them.
fn main_std2(a: i32, b: i32) -> i32 { return 2; }

fn main_gnu1() -> i32 { return 0; }

fn main_gnu3() -> i32 { return 0; }

fn main_gnu4(a: i32, b: i32) -> i32 { return 2; }

fn main_gnu5(a: i32, b: i32) -> i32 { return 2; }

fn main_gnu6(a: i32, b: i32) -> i32 { return 2; }

fn main_gnu7(a: i32) -> i32 { return 1; }

fn main_darwin1(a: i32, b: i32, c: i32, d: i32) -> i32 { return 4; }

fn wmain_ms1(a: i32, b: i32) -> i32 { return 2; }

fn wmain_ms2(a: i32, b: i32, c: i32) -> i32 { return 3; }

fn main_invalid1_ret(a: i32) -> f32 { return 0.0; }

fn main() -> i32 {
    var bad: i32 = 0;
    if (main_std2(1, 2) != 2) { bad += 1; }
    if (main_gnu1() != 0) { bad += 1; }
    if (main_gnu3() != 0) { bad += 1; }
    if (main_gnu4(1, 2) != 2) { bad += 1; }
    if (main_gnu5(1, 2) != 2) { bad += 1; }
    if (main_gnu6(1, 2) != 2) { bad += 1; }
    if (main_gnu7(1) != 1) { bad += 1; }
    if (main_darwin1(1, 2, 3, 4) != 4) { bad += 1; }
    if (wmain_ms1(1, 2) != 2) { bad += 1; }
    if (wmain_ms2(1, 2, 3) != 3) { bad += 1; }
    if (main_invalid1_ret(1) != 0.0) { bad += 1; }
    return bad;
}
