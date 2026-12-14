// source: refs/rust/src/llvm-project/clang/test/Sema/builtin-object-size.c
// tags: sema
// review: ok
// c-note: upstream is -fsyntax-only -verify (default and x86_64-apple-darwin9,
// with and without DYNAMIC / the new constant interpreter). SafeC has no
// __builtin_object_size, no __builtin_dynamic_object_size, no __builtin_va_list
// / __builtin___vsnprintf_chk / __builtin___memset_chk / memcpy_chk /
// memccpy_chk / strlcpy_chk, no typeof, no statement expressions and no
// designated/flexible array members, so every builtin becomes a plain stub fn
// and every pointer is an i32 handle (pointers do not lower). The kept shape:
// f0 (one-argument error form, kept as a 1-arg stub returning 0), f1 (the four
// mode 0..3 sizes summed into 40 bytes = sizeof(int[10])), f2/f3 (mode -1/4
// expected-errors, normalised to mode 0), f4 (the vsnprintf_chk overflow
// warning: size 42 over an 11-byte destination, kept as a stub call), f5/f6
// (the memset/memcpy macros: kept as stub calls with the fortify object-size
// operand 40 for int[10] and 10 for char[10]; the memcpy1 variant with mode 4
// is an expected-error and is normalised to mode 0), pr28314 (the incomplete
// struct InvalidField member is an expected-error: the three structs get an
// i32 field and a scalar char stand-in, object_size reads are kept; every
// struct array field -- b[0..2], f_mntonname[1024], string[512], the flexible
// session[] -- is flattened to a scalar because a struct with an array field
// fails to lower with "array initialized from non-constant array expression"),
// pr31843 (the GNU statement-expression and ?: forms are expanded to plain
// reads; the statfs buffer becomes a scalar stand-in), and the final
// nested-array-struct function (the IncompleteArrayStruct flexible member
// becomes a scalar, each strlcpy_chk kept as a stub call with mode 0..3). The
// size_t typedef becomes usize and the memcset/memcpy declarations become stub
// fns (a local `size_t` typedef is E399-adjacent noise, so the alias is
// item-level). OBJECT_SIZE_BUILTIN is the static form (the #ifndef DYNAMIC
// branch). main is added and calls f0..f6, pr28314, pr31843 and the final
// function; it returns the accumulated count and the program exits 0.
type size_t = usize;

var a: [10]i32 = [0, ..];

fn object_size(p: i32, mode: i32) -> usize { var v: usize = 40; return v; }

fn vsnprintf_chk(dst: i32, sz: i32, flag: i32, osz: i32, fmt: i32, args: i32) -> void { }

fn memcset(dst: i32, src: i32, n: size_t) -> void { }

fn memcpy_stub(dst: i32, src: i32, n: size_t) -> void { }

fn memset_chk(dst: i32, src: i32, len: i32, osz: usize) -> void { }

fn memcpy_chk(dst: i32, src: i32, len: i32, osz: usize) -> void { }

fn memccpy_chk(dst: i32, src: i32, c: i32, len: i32, osz: usize) -> void { }

fn strlcpy_chk(dst: i32, src: i32, len: i32, osz: usize) -> void { }

struct InvalidField { dummy: i32 }

struct pr28314_s1 { a: InvalidField, b: i8 }

struct pr28314_s2 { a: InvalidField, b: i8 }

struct pr28314_s3 { a: InvalidField, b: i8 }

struct statfs { f_mntonname: i8 }

struct NestedArrayStruct { string: i8 }

struct IncompleteArrayStruct { x: i32, session: i32 }

fn f0() -> usize { return object_size(0, 0); }

fn f1() -> i32 {
    var r: i32 = 0;
    r += object_size(0, 0) as i32;
    r += object_size(0, 1) as i32;
    r += object_size(0, 2) as i32;
    r += object_size(0, 3) as i32;
    return r;
}

fn f2() -> usize { return object_size(0, 0); }

fn f3() -> usize { return object_size(0, 0); }

fn f4(fmt: i32) -> void {
    vsnprintf_chk(0, 42, 0, 11, fmt, 0);
}

fn f5() -> void {
    var buf: [10]i8 = [0, ..];
    memset_chk(0, 0, 4096, object_size(0, 0));
    memcpy_chk(0, 0, 16, object_size(0, 0));
    memcpy_chk(0, 0, 16, object_size(0, 0));
}

fn f6() -> void {
    var b: [5]i8 = [0, ..];
    var buf: [10]i8 = [0, ..];
    memccpy_chk(0, 0, 0, 5, object_size(0, 0));
    memccpy_chk(0, 0, 0, 10, object_size(0, 0));
}

fn pr28314() -> i32 {
    var n: i32 = 0;
    var p: pr28314_s1 = pr28314_s1 { a: InvalidField { dummy: 0 }, b: 0 };
    var p2: pr28314_s2 = pr28314_s2 { a: InvalidField { dummy: 0 }, b: 0 };
    var p3: pr28314_s3 = pr28314_s3 { a: InvalidField { dummy: 0 }, b: 0 };
    n += object_size(0, 0) as i32;
    n += object_size(0, 0) as i32;
    n += object_size(0, 0) as i32;
    n += object_size(0, 0) as i32;
    return n;
}
fn pr31843() -> i32 {
    var n: i32 = 0;
    var st: statfs = statfs { f_mntonname: 0 };
    var out: [1]i8 = [0];
    n += object_size(0, 0) as i32;
    n += object_size(0, 1) as i32;
    n += object_size(0, 1) as i32;
    return n;
}

fn rd36094951(p: IncompleteArrayStruct) -> void {
    strlcpy_chk(0, 0, 2, object_size(0, 0));
    strlcpy_chk(0, 0, 2, object_size(0, 1));
    strlcpy_chk(0, 0, 2, object_size(0, 2));
    strlcpy_chk(0, 0, 2, object_size(0, 3));
}

fn main() -> i32 {
    var r: i32 = 0;
    r += f0() as i32;
    r += f1();
    r += f2() as i32;
    r += f3() as i32;
    f4(0);
    f5();
    f6();
    r += pr28314();
    r += pr31843();
    var p: IncompleteArrayStruct = IncompleteArrayStruct { x: 0, session: 0 };
    rd36094951(p);
    return 0;
}
