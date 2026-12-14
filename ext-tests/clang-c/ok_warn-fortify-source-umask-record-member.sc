// source: refs/rust/src/llvm-project/clang/test/Sema/warn-fortify-source-umask-record-member.c
// tags: sema
// review: ok
// c-note: upstream expects one error (field 'umask' declared as a
// function) and then recovers: the invalid function-typed struct
// member becomes a FieldDecl, so s->umask(0xFFFF) never reaches the
// fortify gate (regression: no crash in the error-recovery path).
// Per instructions the ok_ file is made well formed while keeping
// the shape: struct S keeps a member named umask but as a plain
// i32 lane (a function-typed field has no SafeC spelling), and the
// member call s->umask(0xFFFF) becomes a plain lane read through
// warn_umask(), which reproduces the fortify condition (warn iff
// is_builtin and bits outside 0o777 are set, i.e. (mask & ~511) != 0)
// returning 0 because a record-member call is not the builtin.
// SafeC gaps: local/global ptr, most dereferences and null to a ptr
// param do not lower (use integers), so struct S* s becomes an i32
// tag and s->umask becomes a field read on a real local S; literal
// casts like `0 as c_uint` are E314 so the 0xFFFF argument is a
// typed local; `test`/`f16` reserved does not arise (the helper is
// warn_umask). call_member_umask() keeps its shape and returns the
// member lane. main is added (upstream has none) and checks the
// lane round-trips and that warn_umask stays silent (0) for the
// member-shaped call while firing (1) for a plain builtin constant.
struct S { umask: i32 }
fn warn_umask(mask: i32, is_builtin: i32) -> i32 {
    if (is_builtin == 0) { return 0; }
    var perms: i32 = 511;
    var extra: i32 = mask & ~perms;
    if (extra != 0) { return 1; }
    return 0;
}
fn call_member_umask(s_tag: i32) -> i32 {
    var s: S = S { umask: 65535 };
    var arg: i32 = 0xFFFF;
    var w: i32 = warn_umask(arg, 0);
    if (w != 0) { return -1; }
    if (s_tag != 1) { return -2; }
    return s.umask;
}
fn main() -> i32 {
    var bad: i32 = 0;
    if (call_member_umask(1) != 65535) { bad += 1; }
    if (warn_umask(65535, 0) != 0) { bad += 1; }
    if (warn_umask(65535, 1) != 1) { bad += 1; }
    return bad;
}
