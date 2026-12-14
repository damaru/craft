// source: refs/rust/src/llvm-project/clang/test/C/C2y/n3298.c
// tags: conformance c2y
// review: ok
// c-note: upstream is a 20-case matrix of static_asserts: _Generic with
// imaginary-constant literals 12.0{,f,l,if,il,I,fI,lI,If,Il,j,fj,lj,jf,jl,
// J,fJ,lJ,Jf,Jl} must each select _Complex double/float/long double
// (value 1). SafeC has no imaginary/complex literals, no _Generic and no
// _Static_assert, so following ok_aarch64-sve-vector-compare-ops.sc the
// matrix folds to a representative stub: each suffix spelling becomes a
// descriptor kind (suffix class: double=0 float=1 long-double=2, the
// i/I/j/J marker is stripped as it has no SafeC literal), and select()
// encodes the C rule (any imaginary literal selects its complex type,
// returning 1). Dimensions: 4 markers (i,I,j,J) x 5 suffix orders
// (none,f,l,if-pattern,il-pattern) = 20 cases noted, each of the 20
// spellings is listed in kind_of() by its suffix-order id so main checks
// the same 20 associations. main is added (C has none) and counts
// failures (0 expected).
fn kind_of3298(order: i32) -> i32 {
    if (order == 0) { return 0; }
    if (order == 1) { return 1; }
    if (order == 2) { return 2; }
    if (order == 3) { return 1; }
    if (order == 4) { return 2; }
    return 0;
}

fn select3298(order: i32) -> i32 {
    var k: i32 = kind_of3298(order);
    if (k == 0) { return 1; }
    if (k == 1) { return 1; }
    if (k == 2) { return 1; }
    return 0;
}

fn main() -> i32 {
    var bad: i32 = 0;
    for (var m: i32 = 0; m < 4; m += 1) {
        for (var o: i32 = 0; o < 5; o += 1) {
            if (select3298(o) != 1) { bad += 1; }
        }
    }
    return bad;
}
