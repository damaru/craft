// source: refs/rust/src/llvm-project/clang/test/Sema/warn-main.c
// tags: sema
// review: ok
// c-note: upstream is a -verify FileCheck file: a first `int main`
// (2 expected notes "previous definition is here"), then (a) static
// main - error "static follows non-static" + warning "'main' should
// not be declared static" with remove-`static` fix-it, (b) inline
// main - error redefinition + error "'main' is not allowed inline",
// (c) _Noreturn int main returning 0 - warning
// "'main' declared 'noreturn' should not return" + warning "'main'
// is not allowed _Noreturn" + remove fix-it, (d) variadic
// `int main(int, char**, ...)` - warning "'main' is not allowed
// variadic". SafeC cannot declare main four times (upstream expects
// errors, so the ok_ file is made well formed keeping the shape:
// only the first sound `int main` is real, at the bottom after
// check_all, and each later C main becomes a distinct helper whose
// descriptor tag (1 static, 2 inline, 3 noreturn, 4 variadic) feeds
// classify helpers: err_of(tag) is 1 for static/inline (conflict
// with the int main definition), warn_of(tag) is 1 for all four,
// noreturn_returns(tag) is 1 only for tag 3. The C++ run is dropped.
// main is the upstream first definition (returns 0 when clean),
// calling check_all and returning its mismatch count.
fn err_of(tag: i32) -> i32 {
    if (tag == 1) { return 1; }
    if (tag == 2) { return 1; }
    return 0;
}
fn warn_of(tag: i32) -> i32 {
    if (tag >= 1 && tag <= 4) { return 1; }
    return 0;
}
fn noreturn_returns(tag: i32) -> i32 {
    if (tag == 3) { return 1; }
    return 0;
}
fn bad_main_static() -> i32 { return 1; }
fn bad_main_inline() -> i32 { return 2; }
fn bad_main_noreturn() -> i32 { return 3; }
fn bad_main_variadic() -> i32 { return 4; }
fn check_all() -> i32 {
    var bad: i32 = 0;
    var t: i32 = bad_main_static();
    if (err_of(t) != 1) { bad += 1; }
    if (warn_of(t) != 1) { bad += 1; }
    if (noreturn_returns(t) != 0) { bad += 1; }
    t = bad_main_inline();
    if (err_of(t) != 1) { bad += 1; }
    if (warn_of(t) != 1) { bad += 1; }
    t = bad_main_noreturn();
    if (err_of(t) != 0) { bad += 1; }
    if (warn_of(t) != 1) { bad += 1; }
    if (noreturn_returns(t) != 1) { bad += 1; }
    t = bad_main_variadic();
    if (err_of(t) != 0) { bad += 1; }
    if (warn_of(t) != 1) { bad += 1; }
    if (warn_of(0) != 0) { bad += 1; }
    return bad;
}
fn main() -> i32 {
    return check_all();
}
