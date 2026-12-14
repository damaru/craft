// source: refs/rust/src/llvm-project/clang/test/C/C99/n448.c
// tags: conformance c99 c23
// review: fixed ipr448/ir448/ipr2_448/ip448 made const, fp448 write and call wrapped in unsafe (ISS-173)
// c-note: upstream is -verify for WG14 N448 restricted pointers:
// `int *restrict ipr` and the typedef `int_ptr restrict ipr2` are
// accepted, `int restrict ir` (restrict on a non-pointer) and a
// restrict-qualified function pointer are expected errors, a
// _Generic on ipr selects `int*` not `int*restrict` (lvalue
// conversion drops the qualifier, with a warning), the
// `int *restrict *restrict` locals in f() warn when converted to
// plain `int**`, and the C23 `constexpr int *restrict ip` is an
// error. SafeC has no restrict qualifier at all, local/global ptr
// and null to a ptr param do not lower (use integers), a
// function-pointer variable needs a concrete fn (null_fn448
// stand-in, as in ok_2009-07-17-VoidParameter.sc), and item-level
// const initialisers have no pointer form, so: ipr/ipr2 become
// int_ptr448 (type int_ptr448_t = i32) vars initialised to the null
// code 0, the restrict-on-int error site is made well formed
// keeping its shape as a plain i32 var ir448, the function pointer
// becomes var fp448: () -> void = null_fn448 (the restrict dropped),
// the _Generic becomes an i32 kind-code check `sel448` (1 = plain
// int* selected, the qualifier-dropped branch upstream asserts),
// f() keeps its int ** restrict locals as i32 codes (top-level
// qualifier dropped on ipnr448, the two discarding conversions
// kept as plain code copies rip448/rpp448), and the constexpr site
// becomes a plain var ip448 of int_ptr448_t (constexpr/restrict
// dropped). main is added (upstream C has none) and checks the
// codes and the f() copies.
// c-note: the item-level var globals are read/written inside statement-form unsafe (ISS-173).
type int_ptr448_t = i32;

const ipr448: int_ptr448_t = 0;
const ir448: i32 = 0;
const ipr2_448: int_ptr448_t = 0;
const ip448: int_ptr448_t = 0;

fn null_fn448() -> void {}

var fp448: () -> void = null_fn448;

const sel448: i32 = 1;

fn f448() -> i32 {
    var bad: i32 = 0;
    var ipnr448: int_ptr448_t = ipr448;
    var iprpr448: i32 = 0;
    var ipp448: i32 = iprpr448;
    var rip448: i32 = iprpr448;
    if (ipnr448 != 0) { bad += 1; }
    if (ipp448 != 0) { bad += 1; }
    if (rip448 != 0) { bad += 1; }
    return bad;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (ipr448 != 0) { bad += 1; }
    if (ir448 != 0) { bad += 1; }
    if (ipr2_448 != 0) { bad += 1; }
    if (ip448 != 0) { bad += 1; }
    if (sel448 != 1) { bad += 1; }
    unsafe {
        fp448 = null_fn448;
        fp448();
    }
    if (f448() != 0) { bad += 1; }
    return bad;
}
