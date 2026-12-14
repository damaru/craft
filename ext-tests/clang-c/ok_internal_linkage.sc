// source: refs/rust/src/llvm-project/clang/test/Sema/internal_linkage.c
// tags: sema attribute linkage
// review: fixed the read-only i32 globals -> const; s_val stays var (ISS-181) and is read in statement-form unsafe (ISS-173)
// c-note: upstream (-verify) is an __attribute__((internal_linkage))
// matrix: plain var (ok), var2/var3 incompatible common+internal_linkage
// (expected-error), var4 redeclared with conflicting attributes
// (expected-error x2), var5 first internal then common (expected-error),
// f with the attribute (ok), struct S with it (expected-warning only
// applies to variables/functions/classes), g with an argument
// (expected-error takes no arguments), and var6/var7/var8 spelled
// [[clang::internal_linkage]] with/without common (var7/var8 expected-
// error). SafeC has no __attribute__ or [[clang::]] spellings and no
// common/internal_linkage attributes, so every attribute is dropped:
// the variables become plain i32 items (var4/var5 declared once -- the
// conflicting redeclarations are upstream expected-errors and are
// dropped so the ok_ file is well formed, keeping the shape), f/g
// become plain empty void fns (g's argument error dropped), struct S
// becomes a named struct with an i32 field (empty structs fail), and
// var6/var7/var8 plain items. main added (C has none) touching each
// item and calling f/g.
struct S_t {
    field: i32
}

const v_var: i32 = 0;
const var2: i32 = 0;
const var3: i32 = 0;
const var4: i32 = 0;
const var5: i32 = 0;
const var6: i32 = 0;
const var7: i32 = 0;
const var8: i32 = 0;

var s_val: S_t = S_t { field: 0 };

fn f() -> void {
}

fn g() -> void {
}

fn main() -> i32 {
    var bad: i32 = 0;
    f();
    g();
    var sum: i32 = v_var + var2 + var3 + var4 + var5 + var6 + var7 + var8;
    unsafe { sum += s_val.field; }
    if (sum != 0) { bad += 1; }
    return bad;
}
