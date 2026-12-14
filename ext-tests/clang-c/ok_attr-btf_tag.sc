// source: refs/rust/src/llvm-project/clang/test/Sema/attr-btf_tag.c
// tags: sema
// review: ok
// c-note: upstream (-verify) expects errors for a no-arg and a two-arg
// btf_decl_tag (each takes one argument), a non-string argument, and
// btf_decl_tag on enums e1/e2/e3 (it only applies to variables, functions,
// structs, unions, classes, members and typedefs). The well-formed part
// tags structs, fields, globals, a function with redeclaring tags,
// parameters and typedefs. SafeC has no btf_decl_tag attribute, so all
// tags are dropped: t1/t2 become plain structs, g1 becomes a global, the
// malformed g2/g3/i1 globals keep their names with value 0, e1/e2/e3
// become plain enums, foo collapses its two tagged declarations into one
// definition taking struct values (arg->a + arg2->a reads both fields),
// and the two typedefs become type aliases (the anonymous struct gets the
// name __t2). main is added for run mode; the C test has none.
struct t1 { a: i32 }
struct t2 { a: i32 }
struct __t2 { a: i32 }

var g1: i32 = 0;
var g2: i32 = 0;
var g3: i32 = 0;
var i1: i32 = 0;
var g1v: t1 = t1 { a: 0 };
var g2v: t2 = t2 { a: 0 };

enum e1 { E1 }
enum e2 { E2 }
enum e3 { E3 }

fn foo(arg: t1, arg2: t2) -> i32 {
    return arg.a + arg2.a;
}

fn convert2(arg: __t2) -> i32 {
    return arg.a;
}

fn main() -> i32 {
    var bad: i32 = 0;
    var a: t1 = t1 { a: 3 };
    var b: t2 = t2 { a: 4 };
    if (foo(a, b) != 7) { bad += 1; }
    var c: __t2 = __t2 { a: 9 };
    if (convert2(c) != 9) { bad += 1; }
    return bad;
}
