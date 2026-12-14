// source: refs/rust/src/llvm-project/clang/test/Sema/callingconv-cast.c
// tags: sema msvc
// review: ok
// c-note: upstream (-verify, -triple i686-pc-windows-msvc,
// -Wcast-calling-convention) expects warnings on casts between cdecl
// and stdcall function pointers, plus fix-it notes suggesting stdcall
// definitions. SafeC has no calling conventions and no function-pointer
// casts, so WINAPI/stdcall are dropped, callback_t is a plain
// (i32) -> void alias, and every source form (direct, via &name,
// through a plain-typed var, through (void*)) folds to a direct plain
// assignment; the `(callback_t)!mismatched` form is dropped as it has
// no plain equivalent. Declaration-only take_callback / take_opaque_fn
// / mismatched_declaration get empty bodies. The C main had no return;
// `return 0` added for SafeC run mode.
type callback_t = (i32) -> void;

fn mismatched_before_winapi(x: i32) -> void {
}

fn mismatched(x: i32) -> void {
}

fn mismatched_declaration(x: i32) -> void {
}

fn suggest_fix_first_redecl(x: i32) -> void {
}

fn take_callback(callback: callback_t) -> void {
}

fn mismatched_stdcall(x: i32) -> void {
}

fn take_opaque_fn(callback: (i32) -> void) -> void {
}

fn main() -> i32 {
    take_callback(mismatched);
    var callback: callback_t = mismatched;
    take_callback(callback);
    callback = mismatched_before_winapi;
    var callback2: (i32) -> void = mismatched;
    take_callback(callback2);
    take_callback(mismatched);
    take_callback(mismatched_declaration);
    take_callback(suggest_fix_first_redecl);
    take_opaque_fn(mismatched_stdcall);
    return 0;
}
