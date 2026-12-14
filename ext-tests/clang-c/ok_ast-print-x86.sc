// source: refs/rust/src/llvm-project/clang/test/Sema/ast-print-x86.c
// tags: sema x86
// review: fixed the c-note now records that assembly keeps the "a"(1) input as `tmp` and adds it, which is where the returned 1 comes from
// c-note: upstream is an -ast-print check: the printed form of one volatile
// asm statement with an "=a" output and "a"/"b" inputs. SafeC has no inline
// assembly and no AST printing, so the asm is dropped and assembly() keeps
// its name and the int local it declared for the "=a" output,
// zero-initialised (C leaves it uninitialised; the asm would have written
// it). The "a"(1) input is kept as `tmp` and added into the output, giving
// the value the asm starts from; the "b"(2) input is not modelled. main is
// added
// for the run-mode area (the C test has none) and calls assembly().
fn assembly() -> i32 {
    var added: i32 = 0;
    var tmp: i32 = 1;
    added += tmp;
    return added;
}

fn main() -> i32 {
    if (assembly() != 1) {
        return 1;
    }
    return 0;
}
