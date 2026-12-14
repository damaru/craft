// source: refs/rust/src/llvm-project/clang/test/Sema/wchar.c
// tags: sema
// review: fixed read of the `var` check_wchar_size array moved into a statement-form `unsafe` block (ISS-173/E401; const array item is ISS-186)
// c-note: upstream -verify runs the default (Linux wchar_t=int) and
// -fwchar-type=short (SHORT_WCHAR, unsigned short) configurations; the
// representative stub keeps the default. SafeC has no wide string literals
// and no distinct wchar_t, so wchar_t is i32 and L"x" is modelled as the
// i32 lane array [120, 0] ('x', NUL). check_wchar_size is the [1]i32 its
// sizeof condition selects (sizeof does not lower in the emitter, so the
// condition is folded). The two upstream expected-errors (t2 wide type with
// narrow literal, t3 char with wide literal) cannot appear in an ok_ file:
// t2 keeps the lane-array form and t3 becomes the well-formed str "x".
// check_wchar_size stays `var` (a `const` array item is ISS-186:
// E600-slice HX_ARRAY at emit), so its read is a statement-form `unsafe`
// block (ISS-173/E401).
// main is added (the C test has none).
type wchar_t = i32;

var check_wchar_size: [1]i32 = [0];

fn foo() -> void {
    var t1: [2]wchar_t = [120, 0];
    var tab: [2]wchar_t = [120, 0];
    var t2: [2]wchar_t = [120, 0];
    var t3: str = "x";
    t1[0] = tab[0];
    t2[0] = t3[0] as i32;
}

fn main() -> i32 {
    foo();
    var r: i32 = 0;
    unsafe { r = check_wchar_size[0]; }
    return r;
}
