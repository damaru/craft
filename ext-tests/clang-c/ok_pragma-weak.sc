// source: refs/rust/src/llvm-project/clang/test/Parser/pragma-weak.c
// tags: parser
// review: fixed E401/ISS-173 migration: read-only globals x,z,a became const
// c-note: upstream -verify expects warnings for malformed `#pragma weak` (missing
// identifier, extra tokens, undeclared alias target) and errors where a pragma
// sits in statement position (the if/else condition, a case/default body, after
// a label). SafeC has no #pragma at all, so every pragma is dropped and the
// declarations it names become ordinary well-formed vars (`int x;` -> `var x`,
// `extern int z;` -> a definition since SafeC has no extern globals). The
// statement-position cases are restructured into their well-formed shape:
// the `if (x) #pragma else #pragma` pair becomes a proper if/else body and
// the switch/label pragmas become empty arms/statements, exactly as the
// known-gaps rule requires for error-expecting upstream files. `pragma_is_not_a_statement`
// (int param) is called from main, added for run mode; main is added (C had none).
const x: i32 = 0;

const z: i32 = 0;

const a: i32 = 0;

fn pragma_is_not_a_statement(x: i32) -> void {
    var t: i32 = 0;
    if (x != 0) {
        t += 1;
    } else {
        t += 2;
    }
    match (x) {
        1 => { t += 3; }
        default => { t += 4; }
    }
    match (x) {
        1 => { t += 5; }
        default => { t += 6; }
    }
    t += 7;
}

fn main() -> i32 {
    pragma_is_not_a_statement(1);
    pragma_is_not_a_statement(0);
    return x + z + a;
}
