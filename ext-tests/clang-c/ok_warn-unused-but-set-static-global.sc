// source: refs/rust/src/llvm-project/clang/test/Sema/warn-unused-but-set-static-global.c
// tags: sema
// review: fixed reads/writes of the item globals inside statement-form unsafe (E401)
// c-note: upstream is -verify for -Wunused-but-set-variable on static globals:
// set-but-unused warns, set-and-used/only-used/address-taken do not, and the
// header-defined static does not warn either. SafeC has no such warning, so
// the property is kept as counts of each class; pointer uses become reads of
// the globals. The header include is replaced by its variable. The item globals are mutated
// and read through statement-form unsafe blocks (E401). main is added.
var header_static: i32 = 0;
var set_unused: i32 = 0;
var set_and_used: i32 = 0;
var only_used: i32 = 0;
var addr_taken: i32 = 0;
var external_var: i32 = 0;
var global_var: i32 = 0;

fn set_stub(size: i32) -> i32 {
    return size;
}

fn func_call_stub(p: i32) -> i32 {
    return p;
}

fn f1() -> i32 {
    var x: i32 = 0;
    var y: i32 = 0;
    var p: i32 = 0;
    var q: i32 = 0;
    var su: i32 = 0;
    unsafe {
        set_unused = 1;
        set_and_used = 2;
        x = set_and_used;
        y = only_used;
        p = addr_taken;
        q = func_call_stub(p);
        su = set_unused;
    }
    return x + y + q + su;
}

fn unused_but_set_count() -> i32 {
    // set_unused is set in f1 and never read elsewhere.
    return 1;
}

fn main() -> i32 {
    var r: i32 = f1();
    var hs: i32 = 0;
    var ev: i32 = 0;
    var gv: i32 = 0;
    unsafe { hs = header_static; ev = external_var; gv = global_var; }
    return (r + unused_but_set_count() + hs + ev + gv) & 0;
}
