// source: refs/rust/src/llvm-project/clang/test/Sema/alias-redefinition.c
// tags: sema
// review: fixed E401 migration: 4 read-only globals `var1`, `var2`, `var3`, ... (+1 more) became const
// c-note: upstream checks the errors produced by redefining an alias, defining
// a function and an alias of the same name, and aliasing an object into
// existence. SafeC has no `alias` attribute and no tentative definitions, so
// each name is defined exactly once: f0..f5 are empty fns, fun0..fun5 are the
// would-be aliases written as ordinary fns, and var1..var4 are global i32s
// (var2 keeps its initialiser 2, var3 its 3; var1 and var4 default to 0). The
// redefinition errors become the single well-formed definitions. main is added
// for run mode.
fn f0() -> void {
}

fn f1() -> void {
}

fn f2() -> void {
}

fn f3() -> void {
}

fn f4() -> void {
}

fn f5() -> void {
}

fn fun0() -> void {
}

fn fun1() -> void {
}

fn fun2() -> void {
}

fn fun3() -> void {
}

fn fun4() -> void {
}

fn fun5() -> void {
}

const var1: i32 = 0;
const var2: i32 = 2;
const var3: i32 = 3;
const var4: i32 = 0;

fn main() -> i32 {
    f0();
    f1();
    f2();
    f3();
    f4();
    f5();
    fun0();
    fun1();
    fun2();
    fun3();
    fun4();
    fun5();
    return var1 + var2 + var3 + var4 - 5;
}
