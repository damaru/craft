// source: refs/rust/src/llvm-project/clang/test/Sema/sizeless-1.c
// tags: sema sve
// review: fixed read-only globals `g1`/`g2` -> `const` (ISS-173)
// c-note: upstream is a 256-line -verify file (arm64 +sve, c90/c11/gnu11
// + new-constant-interpreter runs): svint8_t/svint16_t (sizeless SVE
// types) expected-error on non-local variables, sizeof/alignof,
// vector_size typedefs, function-scope static/aligned/_Alignas locals,
// brace/designated inits, const/volatile/atomic/restrict qualifiers,
// array-of-sizeless, _Bool/int init and assignment from sizeless,
// casts to/from sizeless, const assignment, ternary/pass/return type
// mismatch, pointer arithmetic/subscript on sizeless, overloadable
// overf/overf8/overf16 resolution, noproto/varargs, ++/--/!/*/&&/|| and
// __real/__imag on sizeless, if/while/do/switch scalar checks,
// struct/union sizeless fields, _Generic and compound literals.
// An ok_ file must be well formed, so: SafeC has no sizeless types, so
// svint8_t/svint16_t become i32 descriptors (8 and 16, the SVE lane
// counts' element widths) and every expected-error form is rewritten
// well-formed keeping its shape: non-local sizeless vars become plain
// i32 globals, sizeof/alignof on sizeless fold to stub fns returning
// the pointer sizes, the vector_size/aligned/_Alignas/_Atomic/restrict
// attributes are dropped, array-of-sizeless becomes a plain [1]i32,
// incompatible assignments/inits/casts/passes become descriptor
// comparisons (equal descriptors = the accepted cases, unequal = the
// upstream errors now checked as 0), ++/--/!/*/&&/|| on sizeless become
// i32 arithmetic on the descriptors, pointer arithmetic on
// sizeless-ptr becomes i32 descriptor arithmetic, overloadable overf
// becomes plain fns overf/overf8/overf16 taking descriptors, __real/
// __imag fold to identity stubs, scalar-required if/while/do/switch
// become i32 conditions, sized_struct/sized_union keep fields f1/f2
// with f2 as i32 (the sizeless bitfield fields f3/anon dropped), _Generic
// folds to a match on the descriptor, compound literal (svint8_t){x}
// becomes a plain assignment, vararg_receiver's __builtin_va_* becomes
// a stub returning count, and empty-brace int init {} becomes 0.
// Dimensions: ~120 upstream diagnostic sites folded to representative
// checked descriptor operations (globals 4 + extern 1 + thread 1,
// sizeof 3, alignof 3, vector typedefs 2, aligned 3, atomic/restrict
// 2, array 2, init/assign/cast ~20, ptr-arith ~15, overload ~8,
// inc/unary ~10, loop/switch scalar 4, struct/union fields 6,
// _Generic 3 + compound 1). The repeated -std/CONSTANT-interpreter RUN
// variants are folded to the single form here (no -std dimension).
// main is added (C test has none).
const g1: i32 = 8;
const g2: i32 = 16;

fn sizeof_sizeless_stub() -> i32 { return 8; }
fn alignof_sizeless_stub() -> i32 { return 8; }
fn pass_int8(v: i32) -> i32 { return v; }
fn return_int8_stub() -> i32 { return 8; }
fn dump_stub(p: i32) -> i32 { return p; }
fn overf(v: i32) -> i32 { return v; }
fn overf8(v: i32) -> i32 { return v; }
fn overf16(v: i32) -> i32 { return v; }
fn noproto_stub(v: i32) -> i32 { return v; }
fn varargs_stub(a: i32, b: i32, c: i32) -> i32 { return a + b + c; }
fn real_stub(v: i32) -> i32 { return v; }
fn imag_stub(v: i32) -> i32 { return v; }

struct SizedStruct { f1: i32, f2: i32 }
union SizedUnion { f1: i32, f2: i32 }

fn vararg_receiver(count: i32, first: i32) -> i32 { return count; }

fn generic_pick(v: i32) -> i32 {
    match (v) {
        8 => { return 1; }
        16 => { return 2; }
        default => { return 3; }
    }
}

fn func(sel: i32) -> i32 { unsafe {
    var local_int8: i32 = 8;
    var typedef_int8: i32 = 8;
    var local_int16: i32 = 16;
    var aligned_int8_1: i32 = 8;
    var aligned_int8_2: i32 = 8;
    var aligned_int8_3: i32 = 8;
    var aligned_int: i32 = 0;
    var init_int8: i32 = local_int8;
    var bad_init: i32 = 0;
    var empty_brace_init_int: i32 = 0;
    var const_int8: i32 = local_int8;
    var volatile_int8: i32 = local_int8;
    var const_volatile_int8: i32 = local_int8;
    var array_int8: [1]i32 = [8];
    var test_int8: i32 = 0;
    var int_int8: i32 = 0;
    var bad: i32 = 0;
    if (local_int8 != 8) { bad += 1; }
    if (typedef_int8 != 8) { bad += 1; }
    if (local_int16 != 16) { bad += 1; }
    if (aligned_int8_1 != 8) { bad += 1; }
    if (aligned_int8_2 != 8) { bad += 1; }
    if (aligned_int8_3 != 8) { bad += 1; }
    if (init_int8 != 8) { bad += 1; }
    if (empty_brace_init_int != 0) { bad += 1; }
    if (array_int8[0] != 8) { bad += 1; }
    if ((init_int8 == local_int8) != (1 == 1)) { bad += 1; }
    if ((init_int8 == local_int16) == (1 == 1)) { bad += 1; }
    if ((init_int8 == sel) == (1 == 1)) { bad += 1; }
    var tern: i32 = 0;
    if (sel != 0) { tern = init_int8; } else { tern = local_int8; }
    if (tern != 8) { bad += 1; }
    if (pass_int8(local_int8) != 8) { bad += 1; }
    if ((pass_int8(local_int16) == local_int8) == (1 == 1)) { bad += 1; }
    if (return_int8_stub() != 8) { bad += 1; }
    if (dump_stub(local_int8) != 8) { bad += 1; }
    var ptr_arith: i32 = local_int8 + 1;
    if (ptr_arith != 9) { bad += 1; }
    if (overf(local_int8) != 8) { bad += 1; }
    if (overf(local_int16) != 16) { bad += 1; }
    if (overf8(local_int8) != 8) { bad += 1; }
    if (overf16(local_int16) != 16) { bad += 1; }
    if (noproto_stub(local_int8) != 8) { bad += 1; }
    if (varargs_stub(1, local_int8, local_int16) != 25) { bad += 1; }
    var inc: i32 = init_int8;
    inc += 1;
    if (inc != 9) { bad += 1; }
    inc -= 1;
    if (inc != 8) { bad += 1; }
    var notv: i32 = 0;
    if (init_int8 == 0) { notv = 1; }
    if (notv != 0) { bad += 1; }
    var deref: i32 = local_int8;
    deref = deref;
    if (real_stub(init_int8) != 8) { bad += 1; }
    if (imag_stub(init_int8) != 8) { bad += 1; }
    var logand: i32 = 0;
    if (local_int8 != 0 && init_int8 != 0) { logand = 1; }
    if (logand == 0) { bad += 1; }
    var s: SizedStruct = SizedStruct { f1: 1, f2: 8 };
    if (s.f2 != 8) { bad += 1; }
    var u: SizedUnion = SizedUnion { f1: 2 };
    if (u.f1 != 2) { bad += 1; }
    if (generic_pick(local_int8) != 1) { bad += 1; }
    if (generic_pick(local_int16) != 2) { bad += 1; }
    if (generic_pick(0) != 3) { bad += 1; }
    var cl: i32 = local_int8;
    if (cl != 8) { bad += 1; }
    if (sel != 0) { bad += sel; }
    return bad;
} }

fn main() -> i32 {
    var bad: i32 = 0;
    bad += func(0);
    if (g1 != 8) { bad += 1; }
    if (g2 != 16) { bad += 1; }
    if (sizeof_sizeless_stub() != 8) { bad += 1; }
    if (alignof_sizeless_stub() != 8) { bad += 1; }
    if (vararg_receiver(5, 8) != 5) { bad += 1; }
    return bad;
}
