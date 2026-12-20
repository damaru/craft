// source: refs/rust/src/llvm-project/clang/test/Sema/format-strings-c90.c
// tags: sema format-strings-c90 c89 darwin
// review: ok
// c-note: Upstream is -std=c89 -Wformat-non-iso for the i386-apple-darwin9
// triple: the non-ISO 'a' length modifier on scanf ("%as", "%a[abc]") warns
// (glibc extension), the C99 %a float conversion and its neighbours
// ("%a", "%afoobar", "%as" with a double, "%a[" etc.) are accepted without
// a length-modifier warning, and "%aS"/"%a[abc]" against a float* warns on
// the pointer type (char**/wchar_t** expected). SafeC has no format
// checking and no scanf in the C99 prelude (declared extern "C" below),
// pointer parameters do not lower, and glibc scanf("%as") would allocate /
// glibc printf("%as", double) is UB-shaped, so: foo's pointer params become
// i32 kind descriptors (sp=char** 1, fp=float* 2, ip=int* 3); ok_a_scanf
// encodes the type rules (%as/%a[abc] expect char**, %aS expects wchar_t**,
// float* mismatches both); the %a float-conversion printf/scanf calls are
// kept verbatim through the real glibc printf (they are well formed C99
// forms glibc accepts: %a with a double, %afoo parsing as %a + literal) but
// the %aS and %a[ printf calls are dropped (glibc %aS expects a wide string
// pointer, passing a double is UB there, not a diagnostic difference).
// scanf("%as", fp) with a float* would corrupt memory under glibc, so those
// scanf calls are dropped and represented only by the descriptor predicate.
// The -Wformat-non-iso warnings themselves cannot be expressed. Added main
// returning 0 (upstream -fsyntax-only, no main).
use io = cinclude("stdio.h");

extern "C" {
    fn scanf(fmt: ptr const c_char, ...) -> c_int;
}

fn ok_a_scanf(desc: i32, wide: i32) -> i32 {
    if (wide == 0) {
        if (desc == 1) { return 1; }
        return 0;
    }
    if (desc == 4) { return 1; }
    return 0;
}

fn foo() -> i32 { unsafe {
    var bad: i32 = 0;
    var sp: i32 = 1;
    var fp: i32 = 2;
    var ip: i32 = 3;
    if (ok_a_scanf(sp, 0) != 1) { bad += 1; }
    if (ok_a_scanf(fp, 0) != 0) { bad += 1; }
    if (ok_a_scanf(fp, 1) != 0) { bad += 1; }
    if (ok_a_scanf(ip, 0) != 0) { bad += 1; }
    io.printf("%a", 1.0);
    io.printf("%afoo", 1.0);
    if (ip + fp + sp != 6) { bad += 1; }
    return bad;
} }

fn main() -> i32 {
    return foo();
}
