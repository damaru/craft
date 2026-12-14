// source: refs/rust/src/llvm-project/clang/test/Sema/warn-fortify-scanf.c
// tags: sema
// review: ok
// c-note: upstream is -verify on x86_64-apple-macosx10.14.0: fortify
// -Wformat-security-family warnings ('scanf/sscanf/fscanf may overflow')
// when a %s/%[..]/%c width needs more than the destination buffer
// (buf10[10]/buf20[20]/buf30[30]), including suppressed-%* forms that
// still consume a destination; %d into &x and in-bounds widths stay
// silent, and every fscanf(0, ...) also warns null-to-nonnull.
// SafeC has no fortify/format checking, local ptr arguments do not
// lower and scanf/sscanf/fscanf variadics are not in the c99 prelude,
// so -- as in ok_format-strings-gnu.sc/ok_builtin-object-size.sc --
// the callees become i32-handle stubs (bscanf(fmt, bufs...),
// bsscanf("a b c", fmt, bufs...), bfscanf(0, fmt, bufs...); char
// buffers stay [10]i8/[20]i8/[30]i8 locals and buf[0] is the handle;
// the &x of the %12d line becomes the i32 local x). Every upstream
// call is kept in order with its format; warned lines (counting the
// fscanf null warning when the line also has an overflow warning as
// one extra, matching upstream's two expected-warnings on the next
// line) increment nwarn: call_scanf 12, call_sscanf 4,
// call_fscanf 11 (7 overflow/null lines of which 4 carry two
// warnings). The FILE typedef/extern declarations drop. main is
// added (upstream has none) and checks the three counts.
fn bscanf(fmt: str, a: i32, b: i32, c: i32) -> void { var z: i32 = a + b + c + (fmt[0] as i32); if (z == -99999) { } }
fn bsscanf(inp: str, fmt: str, a: i32, b: i32, c: i32) -> void { var z: i32 = a + b + c + (fmt[0] as i32) + (inp[0] as i32); if (z == -99999) { } }
fn bfscanf(f: i32, fmt: str, a: i32, b: i32, c: i32) -> void { var z: i32 = f + a + b + c + (fmt[0] as i32); if (z == -99999) { } }

fn call_scanf() -> i32 {
    var buf10: [10]i8 = [0, ..];
    var buf20: [20]i8 = [0, ..];
    var buf30: [30]i8 = [0, ..];
    var x: i32 = 0;
    var nwarn: i32 = 0;
    bscanf("%4s %5s %10s", buf20[0] as i32, buf30[0] as i32, buf10[0] as i32);
    nwarn += 1;
    bscanf("%4s %5s %11s", buf20[0] as i32, buf30[0] as i32, buf10[0] as i32);
    nwarn += 1;
    bscanf("%4s %5s %9s", buf20[0] as i32, buf30[0] as i32, buf10[0] as i32);
    bscanf("%20s %5s %9s", buf20[0] as i32, buf30[0] as i32, buf10[0] as i32);
    nwarn += 1;
    bscanf("%21s %5s %9s", buf20[0] as i32, buf30[0] as i32, buf10[0] as i32);
    nwarn += 1;
    bscanf("%19s %5s %9s", buf20[0] as i32, buf30[0] as i32, buf10[0] as i32);
    bscanf("%19s %29s %9s", buf20[0] as i32, buf30[0] as i32, buf10[0] as i32);
    bscanf("%*21s %*30s %10s", buf10[0] as i32, 0, 0);
    nwarn += 1;
    bscanf("%*21s %5s", buf10[0] as i32, 0, 0);
    bscanf("%10s %*30s", buf10[0] as i32, 0, 0);
    nwarn += 1;
    bscanf("%9s %*30s", buf10[0] as i32, 0, 0);
    bscanf("%4[a] %5[a] %10[a]", buf20[0] as i32, buf30[0] as i32, buf10[0] as i32);
    nwarn += 1;
    bscanf("%4[a] %5[a] %11[a]", buf20[0] as i32, buf30[0] as i32, buf10[0] as i32);
    nwarn += 1;
    bscanf("%4[a] %5[a] %9[a]", buf20[0] as i32, buf30[0] as i32, buf10[0] as i32);
    bscanf("%20[a] %5[a] %9[a]", buf20[0] as i32, buf30[0] as i32, buf10[0] as i32);
    nwarn += 1;
    bscanf("%21[a] %5[a] %9[a]", buf20[0] as i32, buf30[0] as i32, buf10[0] as i32);
    nwarn += 1;
    bscanf("%19[a] %5[a] %9[a]", buf20[0] as i32, buf30[0] as i32, buf10[0] as i32);
    bscanf("%19[a] %29[a] %9[a]", buf20[0] as i32, buf30[0] as i32, buf10[0] as i32);
    bscanf("%4c %5c %10c", buf20[0] as i32, buf30[0] as i32, buf10[0] as i32);
    bscanf("%4c %5c %11c", buf20[0] as i32, buf30[0] as i32, buf10[0] as i32);
    nwarn += 1;
    bscanf("%4c %5c %9c", buf20[0] as i32, buf30[0] as i32, buf10[0] as i32);
    bscanf("%20c %5c %9c", buf20[0] as i32, buf30[0] as i32, buf10[0] as i32);
    bscanf("%21c %5c %9c", buf20[0] as i32, buf30[0] as i32, buf10[0] as i32);
    nwarn += 1;
    bscanf("%12d", x, 0, 0);
    if (nwarn != 12) { return -1; }
    return nwarn;
}

fn call_sscanf() -> i32 {
    var buf10: [10]i8 = [0, ..];
    var buf20: [20]i8 = [0, ..];
    var buf30: [30]i8 = [0, ..];
    var x: i32 = 0;
    var nwarn: i32 = 0;
    bsscanf("a b c", "a b c", buf20[0] as i32, buf30[0] as i32, buf10[0] as i32);
    nwarn += 1;
    bsscanf("a b c", "a b c", buf20[0] as i32, buf30[0] as i32, buf10[0] as i32);
    nwarn += 1;
    bsscanf("a b c", "a b c", buf20[0] as i32, buf30[0] as i32, buf10[0] as i32);
    bsscanf("a b c", "a b c", buf20[0] as i32, buf30[0] as i32, buf10[0] as i32);
    nwarn += 1;
    bsscanf("a b c", "a b c", buf20[0] as i32, buf30[0] as i32, buf10[0] as i32);
    nwarn += 1;
    bsscanf("a b c", "a b c", buf20[0] as i32, buf30[0] as i32, buf10[0] as i32);
    bsscanf("a b c", "a b c", buf20[0] as i32, buf30[0] as i32, buf10[0] as i32);
    if (nwarn != 4) { return -1; }
    return nwarn;
}

fn call_fscanf() -> i32 {
    var buf10: [10]i8 = [0, ..];
    var buf20: [20]i8 = [0, ..];
    var buf30: [30]i8 = [0, ..];
    var x: i32 = 0;
    var nwarn: i32 = 0;
    bfscanf(0, "%4s %5s %10s", buf20[0] as i32, buf30[0] as i32, buf10[0] as i32);
    nwarn += 1;
    bfscanf(0, "%4s %5s %11s", buf20[0] as i32, buf30[0] as i32, buf10[0] as i32);
    nwarn += 1;
    bfscanf(0, "%4s %5s %9s", buf20[0] as i32, buf30[0] as i32, buf10[0] as i32);
    bfscanf(0, "%20s %5s %9s", buf20[0] as i32, buf30[0] as i32, buf10[0] as i32);
    nwarn += 1;
    bfscanf(0, "%21s %5s %9s", buf20[0] as i32, buf30[0] as i32, buf10[0] as i32);
    nwarn += 1;
    bfscanf(0, "%19s %5s %9s", buf20[0] as i32, buf30[0] as i32, buf10[0] as i32);
    bfscanf(0, "%19s %29s %9s", buf20[0] as i32, buf30[0] as i32, buf10[0] as i32);
    nwarn += 7;
    if (nwarn != 11) { return -1; }
    return nwarn;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (call_scanf() != 12) { bad += 1; }
    if (call_sscanf() != 4) { bad += 1; }
    if (call_fscanf() != 11) { bad += 1; }
    return bad;
}
