// source: refs/rust/src/llvm-project/clang/test/Sema/overloaded-func-transparent-union.c
// tags: sema
// review: ok
// c-note: upstream (expected-no-diagnostics, PR9406) declares Class/Instance
// (a transparent_union wrapping Class*), two overloadable Class_Init
// functions writing through this.object, and main calling it with "Hello "
// and " World". Known gaps: local/global ptr and most derefs do not lower
// (use integers), str has no length/equality, and SafeC has no overloading or
// transparent unions, so: Class and Instance merge into one i32-descriptor
// struct (str field -> i32 length descriptor: 6 for "Hello ", 6 for " World"),
// the two Class_Init overloads become class_init2 (two string args, second
// stored in str2) and class_init1 (one string arg, stored in both fields,
// whose value is never read back in C), taking and returning the descriptor
// integer the way the transparent union passed the Class* implicitly. main
// keeps its C shape. A struct return is used instead of mutating through a
// pointer (param assignment is E003; derefs do not lower).
struct Cls { s: i32, s2: i32 }
fn class_init2(s: i32, s2: i32) -> Cls { return Cls { s: s, s2: s2 }; }
fn class_init1(s: i32) -> Cls { return Cls { s: s, s2: s }; }
fn main() -> i32 {
    var bad: i32 = 0;
    var o1: Cls = class_init2(6, 6);
    if (o1.s != 6) { bad += 1; }
    if (o1.s2 != 6) { bad += 1; }
    var o2: Cls = class_init1(5);
    if (o2.s != 5) { bad += 1; }
    if (o2.s2 != 5) { bad += 1; }
    return bad;
}
