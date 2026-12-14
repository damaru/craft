// source: refs/rust/src/llvm-project/clang/test/Sema/gh170072.c
// tags: sema
// review: fixed item array a stays var, its read is inside unsafe (ISS-186 const array init)
// c-note: upstream is -verify: int a[-1] errors (negative array size) and
// f() declares extern int a[] then derefs *a. SafeC cannot declare a
// negative-size array, and ptr deref does not lower (null to a ptr param
// also does not lower; assigning to a param is E003). Normalised: the
// negative-size decl becomes a[1] (kept well-formed, shape retained) as an
// item-level var, and f's extern-decl + *a becomes a read of a[0] through
// a local index (integer handle for the extern array). main added
// (upstream has none), calls f and returns 0.
var a: [1]i32 = [0, ..];

fn f() -> i32 {
    var x: i32 = 0;
    unsafe { x = a[0]; }
    if (x == 99) { x += 1; }
    return 0;
}

fn main() -> i32 {
    var r: i32 = f();
    return r;
}
