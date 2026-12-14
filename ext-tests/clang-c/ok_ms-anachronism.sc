// source: refs/rust/src/llvm-project/clang/test/Parser/ms-anachronism.c
// tags: parser ms-extensions
// review: fixed the read of the struct global s moved into a statement-form unsafe block (E401)
// c-note: upstream is one line: `struct {} __cdecl s;` warns that
// __cdecl only applies to function types. SafeC has no __cdecl and
// empty structs fail (E114/E600), so the empty struct gains an i32
// field, the calling-convention qualifier is dropped, and s keeps its
// shape as a well-formed global (the warning disappears with the
// qualifier). main is added for run mode (the C test has none).
struct s_ty { x: i32 }

var s: s_ty = s_ty { x: 0 };

fn main() -> i32 {
    var sx: i32 = 0;
    unsafe { sx = s.x; }
    if (sx != 0) { return 1; }
    return 0;
}
