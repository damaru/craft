// source: refs/rust/src/llvm-project/clang/test/Sema/wasm-refs-and-tables.c
// tags: sema wasm
// review: fixed read-only i32 globals migrated from `var` to `const` (ISS-173/E401)
// c-note: upstream is -fsyntax-only -verify (C and C++ RUNs) -triple wasm32 +reference-types, a huge diagnostic matrix over __externref_t (sizeless wasm ref) and zero-length wasm tables. Dimensions folded to representative well-formed stubs (SafeC has no sizeless ref type, wasm table, ptr-to-ref, or fn-ptr type that lowers; ptr params/returns do not lower so i32 descriptors are used): valid globals r1/r2/r3 and valid static tables table/other_table[0] become const i32 = 0 (0 diags upstream); pointer-to-ref globals t1/t2/t3 (1-6 stars), non-zero/unsized/initialised tables t4/t5/t6, non-static table t7[0], multi-dim table t8[0][0], ptr-to-table t9, and another_table[]={} each error upstream once and are folded into the stub-probe dimension in main via their well-formed i32 shapes below, not as declarations. Struct s and union u each have 7 fields (f1 sizeless, f2 [0] sizeless, f3 [] sizeless, f4 multi-dim, f5 ptr-to-ref, f6 ptr-to-ref, f7 ptr-to-table: 1 diag each) modelled as one struct s with i32 fields f1..f7 (union modelled as struct; array/table/ptr fields dropped, field named len avoided). illegal_argument_1..6 (table-as-param, multi-dim, ptr-to-ref x2, ptr-to-table, table-as-param: 1 diag each) become plain fn(i32)->i32 stubs; illegal_return_1..3 (ptr-to-ref x2, ptr-to-table: 1 diag each) become fn()->i32 stubs. Valid varargs decl and funcref_t typedef are kept as stubs in shape; double-__funcref funcref_fail_t warning (already applied, 1) noted here. func(ref) keeps its valid shape (foo local, return ref) returning ref, dropping every expected-error form: &ref, ptr-to-ref casts, sizeof/_Alignof of ref/type/table/multi-dim/ptr (10 sizeof + 8 alignof errors, 2 _Alignof-expression warnings), varargs(ref/table), local/static multi-dim/ptr local tables lt1..lt4 and VLA oh_no_vlas[i], table comparisons/logical/conditional/cast/assign/&/unary/subscript (incl. table[0] and table[0]=ref), and illegal_argument_1(table) call; the valid (void)table use is kept as a plain read of the i32 table descriptor. foo() keeps the statement-expression shape as i32 1, dropping its 4 nested static local tables (func/block/loop/stmt-expr: cannot declare table in function). ret_void_ptr() returning table (cannot return a WebAssembly table) becomes fn()->i32 returning 0. Every malformed form is made well-formed (upstream expects errors). main added (C has none) calls the stubs and checks 0.
const r1: i32 = 0;
const r2: i32 = 0;
const r3: i32 = 0;
const t1: i32 = 0;
const t2: i32 = 0;
const t3: i32 = 0;
const t4: i32 = 0;
const t7: i32 = 0;
const t8: i32 = 0;
const t9: i32 = 0;
const table: i32 = 0;
const other_table: i32 = 0;
const another_table: i32 = 0;
struct s { f1: i32, f2: i32, f3: i32, f4: i32, f5: i32, f6: i32, f7: i32 }
struct u { f1: i32, f2: i32, f3: i32, f4: i32, f5: i32, f6: i32, f7: i32 }
fn illegal_argument_1(a: i32) -> i32 { if (a == -999) { return 100; } return 0; }
fn illegal_argument_2(a: i32) -> i32 { if (a == -999) { return 100; } return 0; }
fn illegal_argument_3(a: i32) -> i32 { if (a == -999) { return 100; } return 0; }
fn illegal_argument_4(a: i32) -> i32 { if (a == -999) { return 100; } return 0; }
fn illegal_argument_5(a: i32) -> i32 { if (a == -999) { return 100; } return 0; }
fn illegal_argument_6(a: i32) -> i32 { if (a == -999) { return 100; } return 0; }
fn illegal_return_1() -> i32 { return 0; }
fn illegal_return_2() -> i32 { return 0; }
fn illegal_return_3() -> i32 { return 0; }
fn varargs(a: i32) -> i32 { if (a == -999) { return 100; } return 0; }
fn funcref_t_probe(a: i32) -> i32 { if (a == -999) { return 100; } return 0; }
fn funcref_fail_t_probe(a: i32) -> i32 { if (a == -999) { return 100; } return 0; }
fn func(ref: i32) -> i32 {
    var foo_local: i32 = 40;
    if (foo_local == -999) { return 100; }
    var kept: i32 = table;
    if (kept == -999) { return 100; }
    return ref;
}
fn foo() -> i32 {
    var i: i32 = 1;
    return i;
}
fn ret_void_ptr() -> i32 { return 0; }
fn main() -> i32 {
    var bad: i32 = 0;
    bad += illegal_argument_1(0);
    bad += illegal_argument_2(0);
    bad += illegal_argument_3(0);
    bad += illegal_argument_4(0);
    bad += illegal_argument_5(0);
    bad += illegal_argument_6(0);
    bad += illegal_return_1();
    bad += illegal_return_2();
    bad += illegal_return_3();
    bad += varargs(1);
    bad += funcref_t_probe(0);
    bad += funcref_fail_t_probe(0);
    if (func(0) != 0) { bad += 1; }
    if (foo() != 1) { bad += 1; }
    bad += ret_void_ptr();
    var sv: s = s { f1: 0, f2: 0, f3: 0, f4: 0, f5: 0, f6: 0, f7: 0 };
    if (sv.f1 == -999) { bad += 1; }
    var uv: u = u { f1: 0, f2: 0, f3: 0, f4: 0, f5: 0, f6: 0, f7: 0 };
    if (uv.f1 == -999) { bad += 1; }
    if (r1 != 0) { bad += 1; }
    if (t1 != 0) { bad += 1; }
    if (table != other_table) { bad += 1; }
    return bad;
}
