// source: refs/rust/src/llvm-project/clang/test/Sema/attr-malloc_span.c
// tags: sema
// review: ok
// c-note: Upstream accepts malloc_span on span-like structs (ptr+size,
// size+ptr, ptr+ptr, ptr+int) and warns for incomplete/non-struct returns,
// 3-field structs, function-pointer fields, enum and _BitInt second
// fields, and too-narrow (short) size fields. SafeC has no malloc_span
// attribute, so the rule is encoded as span_class(kind) -> 0 ok, 1 warn,
// over the ten upstream shapes (kind 0..3 ok, 4..9 warn). The void*
// fields become i32 (ptr does not lower), the enum field becomes i32
// (enum-typed struct fields fail to lower), _BitInt(16) becomes i32, and
// the incomplete struct gets a dummy field. main added.
struct span { ptr: i32, n: i32 }
struct span2 { n: i32, ptr: i32 }
struct span3 { ptr: i32, ptr2: i32 }
struct span4 { ptr: i32, n: i32 }
struct incomplete_span { dummy: i32 }
struct too_long_span { ptr: i32, n: i32, n2: i32 }
struct func_span { func_ptr: i32, n: i32 }
struct enum_span { ptr: i32, field: i32 }
struct bit_span { ptr: i32, n: i32 }
struct short_span { ptr: i32, n: c_short }

fn span_class(kind: i32) -> i32 {
    if (kind >= 0 && kind <= 3) { return 0; }
    return 1;
}

fn make_span() -> span { return span { ptr: 0, n: 0 }; }

fn main() -> i32 {
    var bad: i32 = 0;
    var k: i32 = 0;
    while (k <= 3) {
        if (span_class(k) != 0) { bad += 1; }
        k += 1;
    }
    k = 4;
    while (k <= 9) {
        if (span_class(k) != 1) { bad += 1; }
        k += 1;
    }
    var s: span = make_span();
    s.n = 16;
    if (s.n != 16) { bad += 1; }
    var sh: short_span = short_span { ptr: 0, n: 0 };
    sh.n = 3;
    if ((sh.n as i32) != 3) { bad += 1; }
    return bad;
}
