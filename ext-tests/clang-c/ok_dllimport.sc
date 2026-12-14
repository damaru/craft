// source: refs/rust/src/llvm-project/clang/test/Sema/dllimport.c
// tags: sema msvc windows
// review: fixed E401 migration: 17 read-only globals became const
// c-note: upstream -verify matrix for __declspec(dllimport)/__attribute__
// ((dllimport)) across MS/GNU/WI configurations: invalid use on
// typedef/enum/struct, globals (import decl, chunk-attributed pointers,
// address-for-init error, definition errors, declare-then-define dropping
// dllimport, redeclarations, static/thread-local errors, local-scope
// redeclarations with different types), functions (decl placements,
// address-for-init, definition error, inline forms, redeclarations incl.
// unknown-type/conflicting-type PR31069/PR32021, static error). SafeC has
// no __declspec/__attribute__, no inline and no __thread, so every named
// global/function is kept once as a plain well-formed var/fn (the ok_
// shape); typedef/enum/struct cases become plain type/enum/struct items
// (Record given i32 field, empty structs fail); pointer globals
// (GlobalDeclChunkAttr etc.) become i32 descriptors (local/global ptr,
// most derefs and null to a ptr param do not lower, use integers);
// function-pointer for init becomes an i32 descriptor assigned 0 (fn
// pointer item kept via type alias only). Configuration branches
// (#ifdef GNU/MS/WI) keep the common shape. main added (C has none).
type typedef1 = i32;
type typedef2 = i32;
type typedef3 = i32;
type funty = (i32) -> i32;
enum Enum { EnumVal }
struct Record { x: i32 }
const GlobalDecl: i32 = 0;
const GlobalDeclChunkAttr: i32 = 0;
const GlobalDeclAttr: i32 = 0;
const ExternGlobalDeclInit: i32 = 1;
const GlobalDeclInit: i32 = 1;
const GlobalDeclChunkAttrInit: i32 = 0;
const GlobalDeclAttrInit: i32 = 1;
const GlobalRedecl1: i32 = 0;
const GlobalRedecl2a: i32 = 0;
const GlobalRedecl2b: i32 = 0;
const GlobalRedecl2c: i32 = 0;
const GlobalRedecl3: i32 = 0;
const GlobalRedecl4: i32 = 0;
const GlobalRedecl5: i32 = 0;
const StaticGlobal: i32 = 0;
const ThreadLocalGlobal: i32 = 0;
const FunForInit: i32 = 0;

fn decl1A() -> i32 { return 0; }
fn decl1B() -> i32 { return 0; }
fn decl2A() -> i32 { return 0; }
fn decl2B() -> i32 { return 0; }
fn def() -> i32 { return 0; }
fn inlineFunc1() -> i32 { return 0; }
fn inlineFunc2() -> i32 { return 0; }
fn redecl1() -> i32 { return 0; }
fn redecl2() -> i32 { return 0; }
fn redecl3() -> i32 { return 0; }
fn redecl4() -> i32 { return 0; }
fn redecl5() -> i32 { return 0; }
fn redecl6() -> i32 { return 0; }
fn redecl7() -> i32 { return 0; }
fn redecl8() -> i32 { return 0; }
fn redecl9() -> i32 { return 0; }
fn staticFunc() -> i32 { return 0; }

fn functionScope() -> i32 {
    var localVarDef: i32 = 1;
    return localVarDef;
}
fn staticLocalFunc() -> i32 {
    var staticLocal: i32 = 0;
    return staticLocal;
}
fn useGlobalRedecl4_wrapper() -> i32 { return GlobalRedecl4; }

fn main() -> i32 {
    var bad: i32 = 0;
    if (GlobalDecl != 0) { bad += 1; }
    if (ExternGlobalDeclInit != 1) { bad += 1; }
    if (GlobalDeclInit != 1) { bad += 1; }
    if (GlobalDeclAttrInit != 1) { bad += 1; }
    if (useGlobalRedecl4_wrapper() != 0) { bad += 1; }
    if (functionScope() != 1) { bad += 1; }
    if (FunForInit != 0) { bad += 1; }
    if (redecl9() != 0) { bad += 1; }
    return bad;
}
