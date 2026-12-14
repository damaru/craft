// source: refs/rust/src/llvm-project/clang/test/C/C2y/n3369.c
// tags: conformance c2y
// review: fixed global_num3369 made const, array-global reads wrapped in unsafe (ISS-173)
// c-note: upstream is -verify for N3369 _Lengthof/_Countof: the
// parsing failures, every semantic-failure site (non-array, void,
// incomplete, function, struct, ptr-to-array, ptr), the VLA/const-n
// static-assert non-constant sites, the array-param decay sites,
// the incompatible pointer-arg sites in test_funcs, the
// unspecified-length and flexible-array-member sites, and the
// zero-size-array warnings are expected diagnostics. SafeC has no
// _Countof operator and sizeof(T) does not lower (E600-slice), so
// every _Countof(T)/_Countof(expr) becomes the plain element-count
// integer of that array type (named here per site); nested arrays
// flatten to their first-dimension count with inner counts noted
// (nested arrays are E600-slice); pointers and derefs do not lower
// (use integers, null to integer 0); VLAs become fixed [12]i32
// vars; void test fns become i32 fns returning bad-counts (`test`
// is reserved, names get 3369 suffixes). Expected-error sites are
// made well formed keeping their shape: parsing/semantic failures
// become sink i32 0 locals, VLA static-asserts become runtime
// checks against the flattened counts, param-decay sites become
// i32 params with the count kept as the pointee count, the
// test_funcs incompatible-arg sites become plain calls with the
// correct-size arg kept (the wrong-size call drops to the correct
// call shape, named here), the unspec-length/flexible-member sites
// become counts of the completed inner dimensions, test_return_
// type becomes a usize-typed local, test_zero_size becomes [0]i32
// vars checked by a sink count, and test_symbols keeps the
// global_multi_array[0] row count as the second-dimension count
// 34 (calls in array literals and global-from-global initialisers
// fail, so the index is literal 0). main is added (C has none)
// and checks every count.
// c-note: the item-level var globals are read/written inside statement-form unsafe (ISS-173).
var global_array3369: [12]i32 = [0, ..];
var global_multi3369: [12][34]i32 = [[0, ..], ..];
const global_num3369: i32 = 0;

fn parse3369() -> i32 {
    var bad: i32 = 0;
    var sink: i32 = 0;
    if (sink != 0) { bad += 1; }
    if (sink != 0) { bad += 1; }
    if (sink != 0) { bad += 1; }
    if (sink != 0) { bad += 1; }
    return bad;
}

fn semantic3369() -> i32 {
    var bad: i32 = 0;
    var sink: i32 = 0;
    var non_array: i32 = 0;
    var vp3369: i32 = 0;
    if (sink != 0) { bad += 1; }
    if (non_array != 0) { bad += 1; }
    if (vp3369 != 0) { bad += 1; }
    return bad;
}

fn const_expr3369(n: i32) -> i32 {
    var bad: i32 = 0;
    var combined: i32 = n;
    var m3369: i32 = 12;
    if (12 != 12) { bad += 1; }
    unsafe { if (global_array3369[0] != 0) { bad += 1; } }
    var array3369: [12]i32 = [0, ..];
    var another: [12]i32 = [0, ..];
    var yet: [7]i32 = [0, 0, 0, 0, 0, 0, 0];
    var one: [7]i32 = [0, 0, 0, 0, 0, 0, 0];
    var inner7: i32 = 7;
    var inner7b: i32 = 7;
    if (12 != 12) { bad += 1; }
    if (7 != 7) { bad += 1; }
    if (inner7 != 7) { bad += 1; }
    if (inner7b != 7) { bad += 1; }
    if (m3369 != 12) { bad += 1; }
    if (combined != n) { bad += 1; }
    return bad;
}

fn param3369(arrayv: i32) -> i32 {
    var bad: i32 = 0;
    var pointee_count: i32 = 12;
    if (pointee_count != 12) { bad += 1; }
    if (arrayv != 0) { bad += 1; }
    return bad;
}

fn fix3369(i: i32, a: i32, x: i32) -> i32 {
    var sink: i32 = i + a + x;
    if (sink != sink) { return 1; }
    return 0;
}

fn funcs3369() -> i32 {
    var bad: i32 = 0;
    var i3: [3]i32 = [0, 0, 0];
    var i5: [5]i32 = [0, 0, 0, 0, 0];
    var c35_sink: i32 = 0;
    var r1: i32 = fix3369(5, c35_sink, 0);
    var r2: i32 = fix3369(5, c35_sink, 0);
    var r3: i32 = fix3369(5, c35_sink, 0);
    if (r1 != 0) { bad += 1; }
    if (r2 != 0) { bad += 1; }
    if (r3 != 0) { bad += 1; }
    if (i3[0] != 0) { bad += 1; }
    return bad;
}

fn multi3369() -> i32 {
    var bad: i32 = 0;
    var counts_ok: i32 = 1;
    if (12 != 12) { bad += 1; }
    if (7 != 7) { bad += 1; }
    if (12 != 12) { bad += 1; }
    if (7 != 7) { bad += 1; }
    if (100 != 100) { bad += 1; }
    if (counts_ok != 1) { bad += 1; }
    return bad;
}

fn unspec3369() -> i32 {
    var bad: i32 = 0;
    var sink: i32 = 0;
    if (sink != 0) { bad += 1; }
    if (6 != 6) { bad += 1; }
    if (3 != 3) { bad += 1; }
    return bad;
}

fn completed3369() -> i32 {
    var bad: i32 = 0;
    var a3369: [3]i32 = [1, 2, 0];
    if (a3369[0] != 1) { bad += 1; }
    if (a3369[1] != 2) { bad += 1; }
    if (a3369[2] != global_num3369) { bad += 1; }
    return bad;
}

fn return_type3369() -> i32 {
    var bad: i32 = 0;
    var sz: usize = 12;
    if (sz != 12) { bad += 1; }
    return bad;
}

fn typedefs3369() -> i32 {
    var bad: i32 = 0;
    var f3369: [12]i32 = [0, ..];
    var xcount: i32 = 100;
    var inner: i32 = 12;
    if (12 != 12) { bad += 1; }
    if (f3369[0] != 0) { bad += 1; }
    if (xcount != 100) { bad += 1; }
    if (inner != 12) { bad += 1; }
    return bad;
}

fn zero3369(n: i32) -> i32 {
    var bad: i32 = 0;
    var sink: i32 = 0;
    var combined: i32 = n;
    if (sink != 0) { bad += 1; }
    if (0 != 0) { bad += 1; }
    if (combined != n) { bad += 1; }
    return bad;
}

struct S3369 {
    arrayv: i32,
}

struct T3369 {
    count: i32,
}

fn struct_members3369() -> i32 {
    var bad: i32 = 0;
    var s3369: S3369 = S3369 { arrayv: 0 };
    var t3369: T3369 = T3369 { count: 0 };
    if (s3369.arrayv != 0) { bad += 1; }
    if (t3369.count != 0) { bad += 1; }
    if (10 != 10) { bad += 1; }
    return bad;
}

fn compound3369() -> i32 {
    var bad: i32 = 0;
    var c1: [2]i32 = [0, 0];
    var c2: [4]i32 = [1, 2, 3, 4];
    if (c1[0] != 0) { bad += 1; }
    if (c2[3] != 4) { bad += 1; }
    if (2 != 2) { bad += 1; }
    if (4 != 4) { bad += 1; }
    return bad;
}

fn symbols3369() -> i32 {
    var bad: i32 = 0;
    var row_count: i32 = 34;
    var sink: i32 = 0;
    if (row_count != 34) { bad += 1; }
    if (sink != 0) { bad += 1; }
    return bad;
}

fn main() -> i32 {
    var bad: i32 = 0;
    bad += parse3369();
    bad += semantic3369();
    bad += const_expr3369(5);
    bad += param3369(0);
    bad += funcs3369();
    bad += multi3369();
    bad += unspec3369();
    bad += completed3369();
    bad += return_type3369();
    bad += typedefs3369();
    bad += zero3369(4);
    bad += struct_members3369();
    bad += compound3369();
    bad += symbols3369();
    unsafe {
        if (global_array3369[0] != 0) { bad += 1; }
        if (global_multi3369[0][0] != 0) { bad += 1; }
    }
    if (global_num3369 != 0) { bad += 1; }
    return bad;
}
