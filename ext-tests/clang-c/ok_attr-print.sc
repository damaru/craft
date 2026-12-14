// source: refs/rust/src/llvm-project/clang/test/Sema/attr-print.c
// tags: sema ms-extensions
// review: fixed E401 migration: 8 read-only globals `x`, `y`, `p32`, ... (+5 more) became const; 2 accesses wrapped in the statement form `unsafe { ... }`; var global `arr` kept mutable
// c-note: upstream is -ast-print -fms-extensions checking the printed form
// of aligned(4)/__declspec(align(4)) variables, an aligned array, const
// functions, __ptr32/__ptr64/__uptr/__sptr pointer qualifiers (single and
// double), an availability attribute, and an asm-renamed extern. SafeC has
// no aligned/availability attributes, no address-space qualifiers, and
// global ptr does not lower, so aligned/availability are dropped, every
// qualified pointer becomes an i32 descriptor (single = 0, double packed
// base*256+inner: uptr32 pair 1, sptr32 pair 256), the aligned array keeps
// its [3]c_short shape, foo/bar keep their const spelling in comments, and
// the asm-renamed extern _libc_intl_domainname becomes a plain str local
// (item-level str globals fail to lower) read for its first two bytes.
// main added; the C test is -ast-print with no main.
const x: i32 = 0;
const y: i32 = 0;
var arr: [3]c_short = [0, ..];
const p32: i32 = 0;
const p64: i32 = 0;
const p32_2: i32 = 0;
const p64_2: i32 = 0;
const p32_3: i32 = 0;
const ppsp32: i32 = 256;

fn foo() -> i32 { return 0; }
fn bar() -> i32 { return 0; }
fn f6(a: i32) -> void {}

fn main() -> i32 {
    var bad: i32 = 0;
    var _libc_intl_domainname: str = "__gi__libc_intl_domainname";
    if (_libc_intl_domainname[0] != 95) { bad += 1; }
    if (_libc_intl_domainname[1] != 95) { bad += 1; }
    if (x != 0) { bad += 1; }
    if (y != 0) { bad += 1; }
    unsafe { if (arr[0] != 0) { bad += 1;  }}
    unsafe { if (arr[2] != 0) { bad += 1;  }}
    if (p32 != 0) { bad += 1; }
    if (p64 != 0) { bad += 1; }
    if (p32_2 != 0) { bad += 1; }
    if (p64_2 != 0) { bad += 1; }
    if (p32_3 != 0) { bad += 1; }
    if (ppsp32 != 256) { bad += 1; }
    if (foo() != 0) { bad += 1; }
    if (bar() != 0) { bad += 1; }
    f6(0);
    return bad;
}
