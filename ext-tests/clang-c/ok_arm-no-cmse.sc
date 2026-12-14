// source: refs/rust/src/llvm-project/clang/test/Sema/arm-no-cmse.c
// tags: sema
// review: ok
// c-note: upstream (thumbv8m.base, no CMSE) expects both cmse attributes to
// be warned as ignored: the typedef's cmse_nonsecure_call and f's
// cmse_nonsecure_entry. SafeC has no attributes, so both are dropped and
// the declarations are made well formed. The callback typedef becomes a
// plain () -> void function-pointer type (as in ok_arm-cmse.sc), and f
// becomes an ordinary empty function. The C test has no main, so one is
// added and it calls f once.
type callback_ns_1t = () -> void;

fn f() -> void {
}

fn main() -> i32 {
    f();
    return 0;
}
