// source: refs/rust/src/llvm-project/clang/test/Sema/gh182737.c
// tags: sema documentation
// review: ok
// c-note: upstream (-verify -Wdocumentation -ast-dump) is only expected
// warnings on the doc comments (@param on a typedef, empty @param/@return
// paragraphs) attached to `typedef int my_int;` and
// `typedef int (*func_t)(int a);`. SafeC has no doc-comment commands or
// warnings, so the comments are dropped and both typedefs keep their
// shape as type aliases (func_t is the fn type (i32) -> i32; no fn-pointer
// variable is materialised, as those do not lower). Added main for run
// mode (upstream has none) returning 0, exercising my_int.
type my_int = i32;

type func_t = (i32) -> i32;

fn main() -> i32 {
    var a: my_int = 0;
    return a;
}
