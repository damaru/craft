// source: refs/rust/src/llvm-project/clang/test/Sema/dllexport.c
// tags: sema msvc windows
// review: fixed E401 migration: 22 read-only globals became const
// c-note: upstream -verify matrix for __declspec(dllexport)/__attribute__
// ((dllexport)): invalid use on typedef/enum/struct (warnings), globals
// (export decl, implies definition, init, declare-then-def, redeclarations
// adding dllexport after use = error vs unused = warning, static/thread-
// local/local-scope errors), functions (decl placements, def, inline,
// redeclarations, static error), precedence over dllimport. SafeC has no
// __declspec/__attribute__, no inline, no __thread and no separate
// declaration/definition distinction for globals, so every named global
// and function is kept once as a plain well-formed var/fn (the ok_ shape):
// typedef/enum/struct invalid-use cases become plain type/struct items
// (struct Record/enum Enum given a member/field, empty structs and
// enum-typed fields fail so Enum->i32 field shape, Record gains i32 x);
// error cases (static/thread-local/local/redecl-after-use) are dropped to
// their single declaration. main added for run mode (C has none).
type typedef1 = i32;
type typedef2 = i32;
type typedef3 = i32;
type funty = (i32) -> i32;
enum Enum { EnumVal }
struct Record { x: i32 }
const GlobalDef: i32 = 0;
const GlobalInit1: i32 = 1;
const GlobalInit2: i32 = 1;
const GlobalDeclInit: i32 = 1;
const GlobalRedecl1: i32 = 0;
const GlobalRedecl2: i32 = 0;
const GlobalRedecl3: i32 = 0;
const GlobalRedecl4: i32 = 0;
const StaticGlobal: i32 = 0;
const ThreadLocalGlobal: i32 = 0;
const PrecedenceExternGlobal1A: i32 = 0;
const PrecedenceExternGlobal1B: i32 = 0;
const PrecedenceExternGlobal2A: i32 = 0;
const PrecedenceExternGlobal2B: i32 = 0;
const PrecedenceGlobal1A: i32 = 0;
const PrecedenceGlobal1B: i32 = 0;
const PrecedenceGlobal2A: i32 = 0;
const PrecedenceGlobal2B: i32 = 0;
const PrecedenceExternGlobalRedecl1: i32 = 0;
const PrecedenceExternGlobalRedecl2: i32 = 0;
const PrecedenceGlobalRedecl1: i32 = 0;
const PrecedenceGlobalRedecl2: i32 = 0;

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
fn staticFunc() -> i32 { return 0; }
fn precedence1A() -> i32 { return 0; }
fn precedence1B() -> i32 { return 0; }
fn precedence2A() -> i32 { return 0; }
fn precedence2B() -> i32 { return 0; }
fn precedenceRedecl1() -> i32 { return 0; }
fn precedenceRedecl2() -> i32 { return 0; }

fn functionScope() -> i32 {
    var localVarDef: i32 = 1;
    return localVarDef;
}
fn staticLocalFunc() -> i32 {
    var staticLocal: i32 = 0;
    return staticLocal;
}
fn useGlobalRedecl3_wrapper() -> i32 { return GlobalRedecl3; }

fn main() -> i32 {
    var bad: i32 = 0;
    if (GlobalDef != 0) { bad += 1; }
    if (GlobalInit1 != 1) { bad += 1; }
    if (GlobalInit2 != 1) { bad += 1; }
    if (GlobalDeclInit != 1) { bad += 1; }
    if (useGlobalRedecl3_wrapper() != 0) { bad += 1; }
    if (functionScope() != 1) { bad += 1; }
    if (redecl4() != 0) { bad += 1; }
    if (PrecedenceGlobal1A != 0) { bad += 1; }
    if (StaticGlobal != 0) { bad += 1; }
    return bad;
}
