// source: refs/rust/src/llvm-project/clang/test/Sema/decl-microsoft-call-conv.c
// tags: sema msvc
// review: fixed restored the five `CrcGenerateTableNoProtoDef*` definitions the translation had merged into the `NoProto*` names
// c-note: upstream (-triple i686-pc-win32, -verify) declares each of
// fastcall/stdcall/thiscall/pascal/vectorcall in three forms: prototype
// with (void), prototype without prototype `()`, and definition `{}`.
// The no-prototype declarations are expected-errors (fastcall/thiscall/
// pascal/vectorcall) or expected-warning (stdcall); the no-prototype
// definitions and the plain no-prototype definition are fine. SafeC has
// no calling-convention qualifiers and no unprototyped functions, so each
// distinct name keeps ONE definition (the `{}` body) as a plain
// `fn name() -> void {}`; the (void) and () declarations are dropped as
// redeclarations, and the expected error/warning diagnostics have no
// SafeC equivalent. Names keep their CrcGenerateTable<Conv>[NoProto|NoProtoDef]
// spelling minus the unspellable `__fastcall` etc. prefix. Main added for
// run mode (no C main) calls every definition once.
fn CrcGenerateTableFastcall() -> void {
}

fn CrcGenerateTableStdcall() -> void {
}

fn CrcGenerateTableThiscall() -> void {
}

fn CrcGenerateTablePascal() -> void {
}

fn CrcGenerateTableVectorcall() -> void {
}

fn CrcGenerateTableNoProtoFastcall() -> void {
}

fn CrcGenerateTableNoProtoStdcall() -> void {
}

fn CrcGenerateTableNoProtoThiscall() -> void {
}

fn CrcGenerateTableNoProtoPascal() -> void {
}

fn CrcGenerateTableNoProtoVectorcall() -> void {
}

fn CrcGenerateTableNoProto() -> void {
}

fn CrcGenerateTableNoProtoDefFastcall() -> void {
}

fn CrcGenerateTableNoProtoDefStdcall() -> void {
}

fn CrcGenerateTableNoProtoDefThiscall() -> void {
}

fn CrcGenerateTableNoProtoDefPascal() -> void {
}

fn CrcGenerateTableNoProtoDefVectorcall() -> void {
}

fn main() -> i32 {
    CrcGenerateTableFastcall();
    CrcGenerateTableStdcall();
    CrcGenerateTableThiscall();
    CrcGenerateTablePascal();
    CrcGenerateTableVectorcall();
    CrcGenerateTableNoProtoFastcall();
    CrcGenerateTableNoProtoStdcall();
    CrcGenerateTableNoProtoThiscall();
    CrcGenerateTableNoProtoPascal();
    CrcGenerateTableNoProtoVectorcall();
    CrcGenerateTableNoProto();
    CrcGenerateTableNoProtoDefFastcall();
    CrcGenerateTableNoProtoDefStdcall();
    CrcGenerateTableNoProtoDefThiscall();
    CrcGenerateTableNoProtoDefPascal();
    CrcGenerateTableNoProtoDefVectorcall();
    return 0;
}
