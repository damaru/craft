// source: refs/rust/src/llvm-project/clang/test/Sema/attr-type-safety.c
// tags: sema
// review: fixed E401 migration: 2 accesses wrapped in the statement form `unsafe { ... }`; var globals `a_tag`, `b_tag` kept mutable; earlier review: restored the dropped A_tag/B_tag declarations the c-note claimed were kept
// c-note: Upstream (-fsyntax-only -verify) checks clang::type_tag_for_
// datatype / pointer_with_type_tag argument validation: six malformed
// datatype-tag attribute forms on extern struct A objects (no arg, wrong
// arg types mpi,1,2 / mpi,not_a_type / mpi,int,int, bad flags
// datatype_wrong1..6), two valid tags A_tag/B_tag plus const int C_tag/
// D_tag, pointer_with_type_tag with <3 args (wrong1), parameter-2 index out
// of bounds for 0/3/huge (wrong2/3/6), parameter-3 index out of bounds for
// 0/3 (wrong4/5; valid range for a 2-parameter fn is 1..2), and the valid
// A_func/C_func declarations. SafeC has no type_tag attributes, struct A
// is empty (empty structs fail, so it gets one i32 field), MPI_Datatype
// (struct A*) and void* params become i32 (ptr to a parameter does not
// lower), and the const-int tags become plain consts. The validation
// rules are encoded as ts_class(kind) -> 0 ok, 1 error, where kind is
// 0 valid tag declarations/functions, 1 malformed type_tag_for_datatype
// args, 2 pointer_with_type_tag arity, 3 parameter index out of bounds;
// valid fns become i32 stubs. main added (upstream is -fsyntax-only).
struct a_struct { x: i32 }
type mpi_datatype = i32;

fn ts_class(kind: i32) -> i32 {
    if (kind == 0) { return 0; }
    return 1;
}

var a_tag: a_struct = a_struct { x: 0 };
var b_tag: a_struct = a_struct { x: 0 };
const c_tag: i32 = 10;
const d_tag: i32 = 20;

fn a_func(p: i32, q: i32) -> i32 { return p + q; }
fn c_func(p: i32, q: i32) -> i32 { return p + q; }

fn main() -> i32 {
    var bad: i32 = 0;
    if (ts_class(1) != 1) { bad += 1; }
    if (ts_class(1) != 1) { bad += 1; }
    if (ts_class(1) != 1) { bad += 1; }
    if (ts_class(1) != 1) { bad += 1; }
    if (ts_class(1) != 1) { bad += 1; }
    if (ts_class(1) != 1) { bad += 1; }
    if (ts_class(0) != 0) { bad += 1; }
    if (ts_class(0) != 0) { bad += 1; }
    if (ts_class(0) != 0) { bad += 1; }
    if (ts_class(0) != 0) { bad += 1; }
    if (ts_class(2) != 1) { bad += 1; }
    if (ts_class(3) != 1) { bad += 1; }
    if (ts_class(3) != 1) { bad += 1; }
    if (ts_class(3) != 1) { bad += 1; }
    if (ts_class(3) != 1) { bad += 1; }
    if (ts_class(3) != 1) { bad += 1; }
    if (ts_class(0) != 0) { bad += 1; }
    if (ts_class(0) != 0) { bad += 1; }
    unsafe { if (a_tag.x != 0) { bad += 1;  }}
    unsafe { if (b_tag.x != 0) { bad += 1;  }}
    if (c_tag != 10) { bad += 1; }
    if (d_tag != 20) { bad += 1; }
    if (a_func(1, 2) != 3) { bad += 1; }
    if (c_func(3, 4) != 7) { bad += 1; }
    var s: a_struct = a_struct { x: 5 };
    if (s.x != 5) { bad += 1; }
    return bad;
}
