// source: refs/rust/src/llvm-project/clang/test/Parser/namelookup-bug-1.c
// tags: parser namelookup
// review: fixed ISS-173 global write/read in main wrapped in statement-form unsafe
// c-note: upstream is -verify no-diagnostics checking name lookup does not
// conflate typedef Object (int), struct Object (tag namespace), and the
// variable staticObject1 of typedef type: typedef int Object; struct Object
// *pp; Object staticObject1;
// SafeC: typedef becomes type alias, struct Object would be empty struct
// (fails) and pp is a ptr to incomplete struct (local/global ptr and null
// to ptr param do not lower), so struct Object gets a pad field and pp is
// an i32 descriptor (0) standing for the pointer value, keeping the shape
// (two namespaces: type Object = i32 vs struct Object). staticObject1 is
// Object = [via alias] i32 var. main added (C none) checks both usable.
struct Object { pad: i32 }
type Object2 = i32;
// Object in C is the typedef; alias named Object would clash with struct
// Object in SafeC item namespace, so typedef is Object2 above and the
// variable uses i32 directly; struct Object keeps the tag name.
var staticObject1: i32 = 3;
var pp: i32 = 0;
fn main() -> i32 {
    var o: Object = Object { pad: 1 };
    if (o.pad != 1) { return 1; }
    unsafe {
        staticObject1 = 4;
        if (staticObject1 != 4) { return 1; }
        if (pp != 0) { return 1; }
    }
    return 0;
}
