// source: refs/rust/src/llvm-project/clang/test/Sema/attr-wasm.c
// tags: sema
// review: ok
// c-note: upstream is -verify on wasm import_name/import_module: no
// argument on name_a/module_a errors, the attributes on variables
// name_b/module_b error (functions only), two/three arguments on
// name_c/name_d/module_c/module_d error, and mismatched redeclarations
// of name_z/module_z warn. SafeC has no wasm import attributes, so
// they are all dropped and every case is a plain well-formed fn
// (name_b/module_b become void fns despite being int variables in C,
// since a variable with a function-only attribute has no SafeC shape);
// name_z/module_z mismatch keeps one definition each. main is added
// for run mode; the C test has none.
fn name_a() -> void { }
fn name_b() -> void { }
fn name_c() -> void { }
fn name_d() -> void { }
fn name_z() -> void { }

fn module_a() -> void { }
fn module_b() -> void { }
fn module_c() -> void { }
fn module_d() -> void { }
fn module_z() -> void { }

fn both() -> void { }

fn main() -> i32 {
    name_a();
    name_b();
    name_c();
    name_d();
    name_z();
    module_a();
    module_b();
    module_c();
    module_d();
    module_z();
    both();
    return 0;
}
