// source: refs/rust/src/llvm-project/clang/test/Sema/invalid-struct-init.c
// tags: sema
// review: fixed the startup field was a copy of module_number (now a 0 descriptor) and restored the dropped zm_shutdown_pcre
// c-note: upstream is -verify expecting errors for a stray `_efree((p))`
// expression inside a struct body and for the unbalanced `{{ }` array
// initializer. An ok_ file must be well formed: the stray body expression is
// dropped, the empty structs get an i32 dummy field (empty structs fail to
// lower), zend_function_entry is a named fn-pointer type field instead of an
// array-of-struct (array-of-struct lowers E600-slice), and the ~22-field
// module-entry initializer is folded to its first lanes (sizeof as usize,
// module_number, "pcre" as a local str field -- an item-level str global
// fails, fn pointers as fields). Pointer parameters become integer ids
// (local/global ptr params do not lower) and sizeof() uses a concrete type.
// main is added (the C test has none).
type ZendFunctionEntry = () -> void;
struct ZendModuleEntry { sz: usize, module_number: i32, name: str, startup: i32, info: i32 }
struct PcreGlobals { pad: i32 }
fn mk0() -> void {}
fn startup_pcre(ty: i32, modno: i32) -> i32 { return modno; }
fn info_pcre(m: i32) -> i32 { return m; }
fn shutdown_pcre(ty: i32, modno: i32) -> i32 { return modno; }
fn ctor_pcre(id: i32) -> i32 { return id; }
fn dtor_pcre(id: i32) -> i32 { return id; }
fn main() -> i32 {
    var globals: PcreGlobals = PcreGlobals { pad: 0 };
    var fe: ZendFunctionEntry = mk0;
    var z: i32 = 0;
    var m: ZendModuleEntry = ZendModuleEntry { sz: z as usize, module_number: 20071006, name: "pcre", startup: 0, info: 1 };
    var r: i32 = (m.module_number - 20071006) + globals.pad + ctor_pcre(0) + dtor_pcre(0) + startup_pcre(0, 0) + shutdown_pcre(0, 0) + info_pcre(m.info) - 1;
    return r;
}
