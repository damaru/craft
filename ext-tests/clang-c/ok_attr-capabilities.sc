// source: refs/rust/src/llvm-project/clang/test/Sema/attr-capabilities.c
// tags: sema
// review: ok
// c-note: upstream is -verify with expected errors/warnings on capability
// attributes (only applies to structs/unions/typedefs, takes one string
// argument, requires capability-typed arguments). SafeC has no capability
// attributes, so they are dropped and every declaration is kept well formed:
// typedefs become type aliases (empty structs gain an i32 field, as empty
// structs fail and ptr members are replaced with the i32 descriptor 0 in the
// union), the error cases (capability on int variables, non-string / wrong
// arity arguments) become plain variables/structs, and Func1..Func31 become
// empty fns. GUI/Worker keep their C shape as i32 globals.
type ThreadRole = i32;
struct Mutex { x: i32 }
struct NotACapability { x: i32 }
union MutexUnion { a: i32, b: ptr c_char }
union MutexUnion2 { a: i32, b: ptr c_char }
struct CustomName { x: i32 }
var Test1: i32 = 0;
var Test2: i32 = 0;
var Test3: i32 = 0;
var Test4: i32 = 0;
var Test5: i32 = 0;
struct Test3Struct { x: i32 }
struct Test4Struct { x: i32 }
struct Test5Struct { x: i32 }
struct Test6Struct { x: i32 }
var GUI: i32 = 0;
var Worker: i32 = 0;
fn Func1() -> void { }
fn Func2() -> void { }
fn Func3() -> void { }
fn Func4() -> void { }
fn Func5() -> void { }
fn Func6() -> void { }
fn Func7() -> void { }
fn Func8() -> void { }
fn Func9() -> void { }
fn Func10() -> void { }
fn Func11() -> void { }
fn Func12() -> void { }
fn Func13() -> void { }
fn Func14() -> void { }
fn Func15() -> void { }
fn Func16() -> void { }
fn Func17() -> void { }
fn Func18() -> void { }
fn Func19() -> void { }
fn Func20() -> void { }
fn Func21() -> void { }
fn Func22() -> void { }
fn Func23() -> void { }
fn Func24() -> void { }
fn Func25() -> void { }
fn Func26() -> void { }
fn Func27() -> void { }
fn Func28() -> void { }
fn Func29() -> void { }
fn Func30() -> void { }
var AlsoNotACapability: i32 = 0;
fn Func31() -> void { }
fn main() -> i32 {
    return 0;
}
