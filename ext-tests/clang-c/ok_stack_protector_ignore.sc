// source: refs/rust/src/llvm-project/clang/test/Sema/stack_protector_ignore.c
// tags: sema
// review: fixed E401: the mutated `global_var` stays `var` and its write/read moved into statement-form `unsafe` blocks (ISS-173); stale E003 note dropped and func's `return 7` body recorded
// c-note: upstream expects warnings "'stack_protector_ignore' attribute
// only applies to local variables" on the global_var and on the
// function func (and on static var2), and an error "'stack_protector_ignore'
// attribute takes no arguments" on var3 with argument (2). An ok_ file
// must be well formed, so the attribute (which has no SafeC form) is
// dropped on every declaration and var3 is taken without its illegal
// argument; the shape is kept as a global var, a fn func, and func2 with
// local var/var2/var3. func's empty C body becomes `return 7` so main can
// check the value it stored in global_var.
// main is added (C test has none) and touches each kept declaration so
// it is not dead.
var global_var: i32 = 0;

fn func() -> i32 { return 7; }

fn func2() -> i32 {
    var v: i32 = 1;
    var var2: i32 = 2;
    var var3: i32 = 3;
    return v + var2 + var3;
}

fn main() -> i32 {
    unsafe { global_var = func(); }
    if (func2() != 6) { return 1; }
    var gv: i32 = 0;
    unsafe { gv = global_var; }
    if (gv != 7) { return 2; }
    return 0;
}
