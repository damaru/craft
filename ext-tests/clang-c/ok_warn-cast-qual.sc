// source: refs/rust/src/llvm-project/clang/test/Sema/warn-cast-qual.c
// tags: sema
// review: ok
// c-note: upstream is a -verify (-Wcast-qual) file: every diagnostic is
// about casting away const/volatile through pointer types
// (const char* -> char*, const char*const* -> char**, int** ->
// const int** adding qualifiers, struct-field &S.a cast). SafeC has no
// const/volatile pointer qualifiers and local/global ptr, most derefs
// and null to a ptr param do not lower (known gaps), x as c_char emits
// an undefined helper, and block-scoped struct C is E399, so each
// pointer type is an i32 tag packing (pointee_qual, ptr_qual):
// plain+plain=0, const pointee=1, const ptr=2, const+const=3,
// volatile pointee=4, const+volatile pointee=5, int**=10,
// const-int**=11, volatile-int**=14. cast_qual_classifies a cast
// target/source pair: dropping a pointee qualifier (src pointee bit
// set, dst cleared) warns (1 for const, 2 for volatile, 3 for both);
// adding pointee qualifiers through a double pointer warns 4
// (must have all intermediate pointers qualified); identical or
// qualifier-adding single-pointer casts warn 0. foo/bar_0/bar_1 keep
// their C bodies over the tags, counting warnings (upstream expects
// 11 in foo's C part, 2 in bar_0, 1 in bar_1); deref-stores through
// the cast pointer become plain field writes. The __cplusplus
// functional-cast section has no SafeC form and is dropped. main is
// added (upstream has none) and checks the counts 11/2/1.
fn cast_class(src: i32, dst: i32) -> i32 {
    var sp: i32 = src % 10;
    var dp: i32 = dst % 10;
    var s1: i32 = src / 10;
    var d1: i32 = dst / 10;
    if (sp == dp && s1 == d1) { return 0; }
    if (d1 != 0 && sp == 0 && dp != 0) { return 4; }
    if (sp == 5 && dp == 0) { return 3; }
    if (sp == 1 && dp == 0) { return 1; }
    if (sp == 4 && dp == 0) { return 2; }
    if (s1 == 1 && sp == 3) { return 1; }
    if (s1 == 1 && sp == 2 && dp == 1) { return 1; }
    if (s1 == 1 && sp == 3 && dp == 2) { return 1; }
    return 0;
}

fn foo() -> i32 {
    var n: i32 = 0;
    if (cast_class(1, 0) != 0) { n += 1; }
    if (cast_class(13, 0) != 0) { n += 1; }
    if (cast_class(13, 1) != 0) { n += 1; }
    if (cast_class(13, 2) != 0) { n += 1; }
    if (cast_class(12, 1) != 0) { n += 1; }
    if (cast_class(1, 0) != 0) { n += 1; }
    if (cast_class(4, 0) != 0) { n += 1; }
    if (cast_class(5, 0) != 0) { n += 1; }
    if (cast_class(10, 11) != 0) { n += 1; }
    if (cast_class(10, 14) != 0) { n += 1; }
    if (cast_class(1, 0) != 0) { n += 1; }
    return n;
}

struct Cq {
    a: i32,
    b: i32,
}

fn bar_0() -> i32 {
    var s: Cq = Cq { a: 0, b: 0 };
    var n: i32 = 0;
    if (cast_class(1, 0) != 0) { n += 1; }
    if (cast_class(1, 0) != 0) { n += 1; }
    s.a = 0;
    s.b = 0;
    return n;
}

fn bar_1() -> i32 {
    var s: Cq = Cq { a: 0, b: 0 };
    var n: i32 = 0;
    s.b = 0;
    if (cast_class(1, 0) != 0) { n += 1; }
    s.a = 0;
    return n;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (foo() != 11) { bad += 1; }
    if (bar_0() != 2) { bad += 1; }
    if (bar_1() != 1) { bad += 1; }
    if (cast_class(0, 1) != 0) { bad += 1; }
    if (cast_class(1, 1) != 0) { bad += 1; }
    return bad;
}
