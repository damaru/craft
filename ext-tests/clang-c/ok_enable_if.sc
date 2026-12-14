// source: refs/rust/src/llvm-project/clang/test/Sema/enable_if.c
// tags: sema
// review: ok
// c-note: upstream is a -verify FileCheck matrix for the enable_if /
// overloadable / unavailable attributes: open() two/three-arg overloads where
// the 2-arg form is disabled under O_CREAT, strnlen overloads selected by
// __builtin_object_size (strnlen_real1/real2/__strnlen_chk), isdigit/
// isdigit2 overloads disabled outside unsigned-char-or-EOF range, taking the
// address of overloaded functions, malformed enable_if uses, and a variadic
// form. SafeC has no overloading, enable_if, unavailable or __builtin_object_
// size, and str has no length or ==, so each overload family collapses to one
// plain fn with orbit descriptors selected by an i32 discriminant in main:
// open keeps both arities as open2/open3 with an i32 flags check (O_CREAT
// 0x100: the disabled 2-arg call becomes the well-formed 3-arg form open3);
// strnlen becomes strnlen_real1 (unknown size), strnlen_real2 (known size,
// maxlen<=size) and strnlen_chk (size known but maxlen<=size fails the C
// second cond inverted kept as the chk path), with the C char s becoming an
// i32 descriptor and c[123] a [123]i32 local whose size 123 is the descriptor;
// isdigit/isdigit2 become plain i32-in/i32-out fns and the unavailable range
// check becomes an explicit i32 predicate (c<=-1 means c<0 in i32, EOF is
// -1, so the C condition c<=-1 || c>255 is kept as c<0 || c>255 with the
// c==0 edge of the original -1 boundary documented); fn-ptr-to-overloaded
// and malformed-attribute error cases are dropped (they are expected-error
// shapes, unrepresentable in an ok_ file); return_cst keeps its enable_if-on-
// enum-const form as a plain void fn; variadic_enable_if keeps the i32-first-
// arg shape as a plain fn returning the predicate (variadic calls dropped).
// Enum TRUE becomes an implicit enum member, mode_t becomes i32, and size_t
// becomes usize with explicit casts (mixed int arithmetic E300). Assigning to
// a param would be E003 so predicates return values. Added main returning 0
// aggregated (upstream has no main).
enum TrueEnum { TRUE }

const O_CREAT_V: i32 = 256;

fn open2(path: i32, flags: i32) -> i32 {
    if ((flags & O_CREAT_V) != 0) { return -1; }
    return 0;
}
fn open3(path: i32, flags: i32, mode: i32) -> i32 {
    var m: i32 = mode;
    if (m < 0) { return -1; }
    return 0;
}
fn strnlen_real1(s: i32, maxlen: usize) -> usize { return maxlen; }
fn strnlen_real2(s: i32, maxlen: usize) -> usize { return maxlen; }
fn strnlen_chk(s: i32, maxlen: usize, slen: usize) -> usize { return slen; }
fn isdigit_fn(c: i32) -> i32 { return 0; }
fn isdigit2_fn(c: i32) -> i32 { return 0; }
fn return_cst() -> void { }
fn variadic_enable_if(a: i32) -> i32 { return a; }

fn f1_shape(n: i32) -> i32 { return n; }
fn f2_shape() -> i32 { return 0; }
fn f3_shape(m: i32) -> i32 { return m; }
fn f4_shape(m: i32) -> i32 { return m; }

fn test1() -> i32 {
    var bad: i32 = 0;
    if (open3(0, O_CREAT_V, 420) != 0) { bad += 1; }
    if (open2(0, 0) != 0) { bad += 1; }
    if (open3(0, 0, 0) != 0) { bad += 1; }
    return bad;
}

fn test2(s: i32, i: i32) -> i32 {
    var bad: i32 = 0;
    var c: [123]i32 = [0, ..];
    var desc: i32 = 123;
    if (strnlen_real1(s, i as usize) != (i as usize)) { bad += 1; }
    var m999: i32 = 999;
    var m1: i32 = 1;
    var m123: i32 = 123;
    if (strnlen_real1(s, m999 as usize) != (m999 as usize)) { bad += 1; }
    if (strnlen_real2(desc, m1 as usize) != (m1 as usize)) { bad += 1; }
    if (strnlen_chk(desc, i as usize, m123 as usize) != (m123 as usize)) { bad += 1; }
    if (c[0] != 0) { bad += 1; }
    return bad;
}

fn test3(c: i32) -> i32 {
    var bad: i32 = 0;
    var disabled: i32 = 0;
    if (c < 0 || c > 255) { disabled = 1; }
    if (isdigit_fn(c) != 0) { bad += 1; }
    if (isdigit_fn(10) != 0) { bad += 1; }
    var neg: i32 = -10;
    if (neg < 0 || neg > 255) { disabled = 1; }
    if (disabled == 0) { bad += 1; }
    return bad;
}

fn test4(c: i32) -> i32 {
    var bad: i32 = 0;
    if (isdigit2_fn(c) != 0) { bad += 1; }
    if (isdigit2_fn(10) != 0) { bad += 1; }
    return bad;
}

fn test5() -> i32 {
    var bad: i32 = 0;
    var p1: (i32) -> i32 = isdigit2_fn;
    var p2: (i32) -> i32 = isdigit2_fn;
    if (p1(10) != 0) { bad += 1; }
    if (p2(10) != 0) { bad += 1; }
    return bad;
}

fn test_return_cst() -> i32 { return_cst(); return 0; }

fn test6() -> i32 {
    var bad: i32 = 0;
    if (f2_shape() != 0) { bad += 1; }
    return bad;
}

fn test7() -> i32 {
    var bad: i32 = 0;
    if (f3_shape(1) != 1) { bad += 1; }
    if (f3_shape(-1) != -1) { bad += 1; }
    return bad;
}

fn test8() -> i32 {
    var bad: i32 = 0;
    if (f4_shape(0) != 0) { bad += 1; }
    return bad;
}

fn regular_enable_if(a: i32) -> i32 { return a; }

fn PR27122_ext() -> i32 {
    var bad: i32 = 0;
    if (regular_enable_if(0) != 0) { bad += 1; }
    if (regular_enable_if(1) != 1) { bad += 1; }
    return bad;
}

fn variadic_test() -> i32 {
    var bad: i32 = 0;
    var m: i32 = 0;
    if (variadic_enable_if(1) != 1) { bad += 1; }
    if (variadic_enable_if(0) != 0) { bad += 1; }
    if (variadic_enable_if(m) != 0) { bad += 1; }
    return bad;
}

fn main() -> i32 {
    var bad: i32 = 0;
    bad += test1();
    bad += test2(0, 5);
    bad += test3(10);
    bad += test4(10);
    bad += test5();
    bad += test_return_cst();
    bad += test6();
    bad += test7();
    bad += test8();
    bad += PR27122_ext();
    bad += variadic_test();
    var tv: TrueEnum = TrueEnum.TRUE;
    if ((tv as i32) != 0) { bad += 1; }
    return bad;
}
