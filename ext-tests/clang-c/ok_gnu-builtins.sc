// source: refs/rust/src/llvm-project/clang/test/Sema/gnu-builtins.c
// tags: sema gnu
// review: fixed read-only global index_glob is const (E401)
// c-note: upstream (-std=gnu17/gnu2x -verify=gnu, and c17/c2x -verify=std)
// is the single line `int index;` with a gnu-error "redefinition of
// 'index' as different kind of symbol" (index is a GNU-mode builtin
// library function from string.h) and no diagnostics in std mode.
// SafeC has no implicit GNU builtin `index` and no header redefinition
// diagnostic, so the error form is dropped and the definition is kept
// well formed as the global index_glob (renamed: bare `index` would
// name the builtin; zero-initialised as SafeC needs a value). No
// string.h/index call is present in the C test to translate. Added
// main for run mode (upstream has none) returning 0.
const index_glob: i32 = 0;

fn main() -> i32 {
    return index_glob - index_glob;
}
