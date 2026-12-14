// source: refs/rust/src/llvm-project/clang/test/Sema/format-attr-missing.c
// tags: sema format-attr-missing c23
// review: ok
// c-note: Upstream is -verify with -Wmissing-format-attribute: f1-f6, f9-f17
// and f20-f22 each get a "may be improved by adding the format attribute"
// warning (with FileCheck fix-its), f7/f8/f18/f19 are the no-warning cases,
// and f10/f13 add the scanf/printf-swapped warnings. SafeC has no format
// attributes, no va_list and no varargs definitions, and pointer parameters
// do not lower, so: the gnu::format-annotated library declarations
// (printf/scanf/vprintf/vscanf/vsprintf/strftime/strfmon/custom_print) are
// dropped or become plain stubs; every `const char *`/`char *` parameter and
// va_list becomes i32 (str would also work as a type but the bodies are then
// empty); variadic f3/f4/f9/f10/f11/f14/f16/f22 collapse to fixed params
// (f3/f4/f11/f14/f16/f22 keep just the fmt param; f16 is written f16x
// because `f16` is reserved E209); struct tm keeps its one
// c_uint field. The bodies keep the shape of the calls that are arguments
// in order (f18: x,z,y out-of-order is also kept, it is well formed) but
// the callee names become the i32 stubs below and the literal-format
// no-warning calls in f7/f8 (vprintf("test"), strftime with "test") are
// dropped because the format argument would be a str passed to an i32
// stub. The warning fix-its themselves cannot be expressed (no format
// checking in SafeC; printf here comes from the real glibc declaration via
// the C99 prelude). Added main returning 0 calling f1/f7/f18/f17 (upstream
// is -fsyntax-only, no main).
struct tm { i: c_uint, }

fn vprintf(fmt: i32, args: i32) -> void { if (fmt + args != 0) { } }
fn vscanf(fmt: i32, args: i32) -> void { if (fmt + args != 0) { } }
fn vsprintf(out: i32, fmt: i32, args: i32) -> void { if (out + fmt + args != 0) { } }
fn custom_print(fmt: i32, args: i32) -> void { if (fmt + args != 0) { } }
fn strftime(s: i32, n: i32, fmt: i32, tmarg: i32) -> void { if (s + n + fmt + tmarg != 0) { } }
fn strfmon(s: i32, n: i32, fmt: i32) -> void { if (s + n + fmt != 0) { } }
fn printf(fmt: i32, x: i32) -> void { if (fmt + x != 0) { } }

fn f1(fmt: i32, args: i32) -> void { vprintf(fmt, args); }
fn f2(fmt: i32, args: i32) -> void { vscanf(fmt, args); }
fn f3(fmt: i32) -> void { vprintf(fmt, 0); }
fn f4(fmt: i32) -> void { vscanf(fmt, 0); }
fn f5(out: i32, format: i32) -> void { vsprintf(out, format, 0); }
fn f6(out: i32, format: i32) -> void { vsprintf(out, format, 0); }
fn f7(out: i32) -> void { if (out != 0) { } }
fn f8(args: i32) -> void { if (args != 0) { } }
fn f9(fmt: i32) -> void { custom_print(fmt, 0); }
fn f10(out: i32) -> void { vscanf(out, 0); vprintf(out, 0); }
fn f11(out: i32) -> void { vsprintf(0, out, 0); }
fn f12(out: i32) -> void { vsprintf(out, 0, 0); vprintf(out, 0); }
fn f13(out: i32, args: i32) -> void { vprintf(out, args); vscanf(out, args); }
fn f14(out: i32) -> void { vscanf(out, 0); vscanf(out, 0); }
fn f15(ch: i32, out: i32) -> void { vprintf(ch, 0); vprintf(out, 0); }
fn f16x(a: i32) -> void { vprintf(a, 0); }
fn f17(fmt: i32, x: i32, y: i32, z: i32) -> void { printf(fmt, x); if (y + z != 0) { } }
fn f18(fmt: i32, x: i32, y: i32, z: i32) -> void { printf(fmt, x); if (y + z != 0) { } }
fn f19(out: i32) -> void { printf(out, 1); }
fn f20(out: i32, len: usize, format: i32) -> void { strftime(out, len as i32, format, 0); }
fn f21(out: i32, len: usize, format: i32, x: i32, y: i32) -> void { strfmon(out, len as i32, format); if (x + y != 0) { } }
fn f22(fmt: i32) -> void { vprintf(fmt, 0); }

fn main() -> i32 {
    f1(0, 0);
    f2(0, 0);
    f7(0);
    f8(0);
    f17(0, 1, 2, 3);
    f18(0, 1, 2, 3);
    f19(0);
    f22(0);
    return 0;
}
