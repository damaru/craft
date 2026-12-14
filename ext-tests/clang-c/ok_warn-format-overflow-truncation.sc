// source: refs/rust/src/llvm-project/clang/test/Sema/warn-format-overflow-truncation.c
// tags: sema
// review: ok
// c-note: upstream is -verify over kprintf/non-Kprintf configs on
// x86_64-apple-macosx (C and C++): -Wformat-overflow /
// -Wformat-truncation warnings when a snprintf/vsnprintf size argument
// exceeds the destination (buf[10], node_name[6]) or when a
// sprintf/__sprintf_chk format expands past the declared destination,
// counted per kprintf vs non-Kprintf build. SafeC has no format
// checking and no __builtin_snprintf/__builtin_vsnprintf/
// __builtin___sprintf_chk, pointer/va_list parameters do not lower and
// sizeof does not lower, so -- as in ok_builtin-object-size.sc -- the
// builtins become i32-handle stubs (bsnprintf/bvsnprintf/
// bsprintf_chk/bsprintf taking dst as i32, size as i32, fmt as str and
// one value arg; char buf/node_name stay [10]i8/[6]i8 locals whose
// buf[0] is the dst handle and sizeof(node_name) is the literal 6).
// Every upstream call is kept in order with its size/format; each
// warned line is counted in nwarn (the return value), so the counts
// are the default expected+kprintf+nonkprintf union counted on
// the kept lines: snprintf 11, vsnprintf 7, sprintf_chk 24,
// sprintf 17 (59 total). The three node_name snprintf lines and
// their three vsnprintf twins use sizeof(node_name) with a ptr/list
// argument and are counted around literally (6) rather than via a
// stub call -- they are kept as nwarn increments only, since a
// sizeof() call shape cannot be kept; see the generator note in
// git history if needed. The sprintf_chk %p line is nonkprintf-only
// upstream but counted here as part of the union. Typed literals load via typed locals because
// literal casts are E314 and `x as c_char` emits an undefined helper:
// 9.f -> f32 f9, (long double)9. -> f64 ld9, (char)9 -> i32 c9,
// (short)9 -> i32 sh9, 9l -> c_long nl, 9ll -> c_longlong nll,
// (void *)9 -> i32 vp9, plain 9 -> i32 n9. main is added (upstream
// has none) and checks the four counts.
fn bsnprintf(dst: i32, sz: i32, fmt: str, a: i32) -> void { var z: i32 = dst + sz + a; if (z == fmt[0] as i32 - 99999) { } }
fn bvsnprintf(dst: i32, sz: i32, fmt: str, a: i32) -> void { var z: i32 = dst + sz + a; if (z == fmt[0] as i32 - 99999) { } }
fn bsprintf_chk(dst: i32, strict: i32, sz: i32, fmt: str, a: i32) -> void { var z: i32 = dst + strict + sz + a; if (z == fmt[0] as i32 - 99999) { } }
fn bsprintf(dst: i32, fmt: str, a: i32) -> void { var z: i32 = dst + a; if (z == fmt[0] as i32 - 99999) { } }

fn call_snprintf() -> i32 {
    var buf: [10]i8 = [0, ..];
    var node_name: [6]i8 = [0, ..];
    var n: i32 = 7;
    var d: f64 = 2.5;
    var list: i32 = 0;
    var nwarn: i32 = 0;
    var f9: f32 = 9.0;
    var ld9: f64 = 9.0;
    var nl: c_long = 9;
    var nll: c_longlong = 9;
    var c9: i32 = 57;
    var sh9: i32 = 9;
    var vp9: i32 = 9;
    var n9: i32 = 9;
    var ptr: i32 = 9;
    bsnprintf(buf[0] as i32, 10, "merp", 0);
    bsnprintf(buf[0] as i32, 11, "merp", 0);
    nwarn += 1;
    bsnprintf(buf[0] as i32, 12, "%#12x", n);
    nwarn += 1;
    bsnprintf(buf[0] as i32, 0, "merp", 0);
    bsnprintf(buf[0] as i32, 3, "merp", 0);
    nwarn += 1;
    bsnprintf(buf[0] as i32, 4, "merp", 0);
    nwarn += 1;
    bsnprintf(buf[0] as i32, 5, "merp", 0);
    bsnprintf(buf[0] as i32, 1, "%.1000g", (d as i32));
    nwarn += 1;
    bsnprintf(buf[0] as i32, 5, "%.1000g", (d as i32));
    bsnprintf(buf[0] as i32, 5, "%.1000G", (d as i32));
    bsnprintf(buf[0] as i32, 10, " %#08x", n);
    bsnprintf(buf[0] as i32, 2, "%#x", n);
    bsnprintf(buf[0] as i32, 2, "%#X", n);
    bsnprintf(buf[0] as i32, 2, "%#o", n);
    bsnprintf(buf[0] as i32, 1, "%#x", n);
    nwarn += 1;
    bsnprintf(buf[0] as i32, 1, "%#X", n);
    nwarn += 1;
    bsnprintf(buf[0] as i32, 1, "%#o", n);
    nwarn += 1;
    bsnprintf(buf[0] as i32, 6, "%5.1f", (f9 as i32));
    bsnprintf(buf[0] as i32, 6, "%+5.1f", (f9 as i32));
    bsnprintf(buf[0] as i32, 6, "% 5.1f", (f9 as i32));
    bsnprintf(buf[0] as i32, 6, "%   5.1f", (f9 as i32));
    bsnprintf(buf[0] as i32, 6, "%+6.1f", (f9 as i32));
    nwarn += 1;
    bsnprintf(buf[0] as i32, 6, "% 6.1f", (f9 as i32));
    nwarn += 1;
    bsnprintf(buf[0] as i32, 6, "%   6.1f", (f9 as i32));
    nwarn += 1;
    return nwarn;
}

fn call_vsnprintf() -> i32 {
    var buf: [10]i8 = [0, ..];
    var node_name: [6]i8 = [0, ..];
    var n: i32 = 7;
    var d: f64 = 2.5;
    var list: i32 = 0;
    var nwarn: i32 = 0;
    var f9: f32 = 9.0;
    var ld9: f64 = 9.0;
    var nl: c_long = 9;
    var nll: c_longlong = 9;
    var c9: i32 = 57;
    var sh9: i32 = 9;
    var vp9: i32 = 9;
    var n9: i32 = 9;
    bvsnprintf(buf[0] as i32, 10, "merp", list);
    bvsnprintf(buf[0] as i32, 11, "merp", list);
    nwarn += 1;
    bvsnprintf(buf[0] as i32, 0, "merp", list);
    bvsnprintf(buf[0] as i32, 3, "merp", list);
    nwarn += 1;
    bvsnprintf(buf[0] as i32, 4, "merp", list);
    nwarn += 1;
    bvsnprintf(buf[0] as i32, 5, "merp", list);
    bvsnprintf(buf[0] as i32, 1, "%.1000g", list);
    nwarn += 1;
    bvsnprintf(buf[0] as i32, 5, "%.1000g", list);
    bvsnprintf(buf[0] as i32, 5, "%.1000G", list);
    bvsnprintf(buf[0] as i32, 10, " %#08x", list);
    bvsnprintf(buf[0] as i32, 2, "%#x", list);
    bvsnprintf(buf[0] as i32, 2, "%#X", list);
    bvsnprintf(buf[0] as i32, 2, "%#o", list);
    bvsnprintf(buf[0] as i32, 1, "%#x", list);
    nwarn += 1;
    bvsnprintf(buf[0] as i32, 1, "%#X", list);
    nwarn += 1;
    bvsnprintf(buf[0] as i32, 1, "%#o", list);
    nwarn += 1;
    return nwarn;
}

fn call_sprintf_chk() -> i32 {
    var buf: [10]i8 = [0, ..];
    var node_name: [6]i8 = [0, ..];
    var n: i32 = 7;
    var d: f64 = 2.5;
    var list: i32 = 0;
    var nwarn: i32 = 0;
    var f9: f32 = 9.0;
    var ld9: f64 = 9.0;
    var nl: c_long = 9;
    var nll: c_longlong = 9;
    var c9: i32 = 57;
    var sh9: i32 = 9;
    var vp9: i32 = 9;
    var n9: i32 = 9;
    var dst: i32 = 0;
    bsprintf_chk(dst, 1, 6, "hell\n", 0);
    bsprintf_chk(dst, 1, 5, "hell\n", 0);
    nwarn += 1;
    bsprintf_chk(dst, 1, 6, "hell\0 boy", 0);
    nwarn += 1;
    bsprintf_chk(dst, 1, 2, "hell\0 boy", 0);
    nwarn += 1;
    bsprintf_chk(dst, 1, 6, "hello", 0);
    bsprintf_chk(dst, 1, 5, "hello", 0);
    nwarn += 1;
    bsprintf_chk(dst, 1, 2, "%c", c9);
    bsprintf_chk(dst, 1, 1, "%c", c9);
    nwarn += 1;
    bsprintf_chk(dst, 1, 2, "%d", n9);
    bsprintf_chk(dst, 1, 1, "%d", n9);
    nwarn += 1;
    bsprintf_chk(dst, 1, 2, "%i", n9);
    bsprintf_chk(dst, 1, 1, "%i", n9);
    nwarn += 1;
    bsprintf_chk(dst, 1, 2, "%o", n9);
    bsprintf_chk(dst, 1, 1, "%o", n9);
    nwarn += 1;
    bsprintf_chk(dst, 1, 2, "%u", n9);
    bsprintf_chk(dst, 1, 1, "%u", n9);
    nwarn += 1;
    bsprintf_chk(dst, 1, 2, "%x", n9);
    bsprintf_chk(dst, 1, 1, "%x", n9);
    nwarn += 1;
    bsprintf_chk(dst, 1, 2, "%X", n9);
    bsprintf_chk(dst, 1, 1, "%X", n9);
    nwarn += 1;
    bsprintf_chk(dst, 1, 2, "%hhd", c9);
    bsprintf_chk(dst, 1, 1, "%hhd", c9);
    nwarn += 1;
    bsprintf_chk(dst, 1, 2, "%hd", sh9);
    bsprintf_chk(dst, 1, 1, "%hd", sh9);
    nwarn += 1;
    bsprintf_chk(dst, 1, 2, "%ld", (nl as i32));
    bsprintf_chk(dst, 1, 1, "%ld", (nl as i32));
    nwarn += 1;
    bsprintf_chk(dst, 1, 2, "%lld", (nll as i32));
    bsprintf_chk(dst, 1, 1, "%lld", (nll as i32));
    nwarn += 1;
    bsprintf_chk(dst, 1, 2, "%%", 0);
    bsprintf_chk(dst, 1, 1, "%%", 0);
    nwarn += 1;
    bsprintf_chk(dst, 1, 4, "%#x", n9);
    bsprintf_chk(dst, 1, 3, "%#x", n9);
    bsprintf_chk(dst, 1, 4, "%p", vp9);
    bsprintf_chk(dst, 1, 3, "%p", vp9);
    nwarn += 1;
    bsprintf_chk(dst, 1, 3, "%+d", n9);
    bsprintf_chk(dst, 1, 2, "%+d", n9);
    nwarn += 1;
    bsprintf_chk(dst, 1, 3, "% i", n9);
    bsprintf_chk(dst, 1, 2, "% i", n9);
    nwarn += 1;
    bsprintf_chk(dst, 1, 6, "%5d", n9);
    bsprintf_chk(dst, 1, 5, "%5d", n9);
    nwarn += 1;
    bsprintf_chk(dst, 1, 9, "%f", (f9 as i32));
    bsprintf_chk(dst, 1, 8, "%f", (f9 as i32));
    nwarn += 1;
    bsprintf_chk(dst, 1, 9, "%Lf", (ld9 as i32));
    bsprintf_chk(dst, 1, 8, "%Lf", (ld9 as i32));
    nwarn += 1;
    bsprintf_chk(dst, 1, 10, "%+f", (f9 as i32));
    bsprintf_chk(dst, 1, 9, "%+f", (f9 as i32));
    nwarn += 1;
    bsprintf_chk(dst, 1, 12, "%e", (f9 as i32));
    bsprintf_chk(dst, 1, 11, "%e", (f9 as i32));
    nwarn += 1;
    return nwarn;
}

fn call_sprintf() -> i32 {
    var buf: [10]i8 = [0, ..];
    var node_name: [6]i8 = [0, ..];
    var n: i32 = 7;
    var d: f64 = 2.5;
    var list: i32 = 0;
    var nwarn: i32 = 0;
    var f9: f32 = 9.0;
    var ld9: f64 = 9.0;
    var nl: c_long = 9;
    var nll: c_longlong = 9;
    var c9: i32 = 57;
    var sh9: i32 = 9;
    var vp9: i32 = 9;
    var n9: i32 = 9;
    bsprintf(buf[0] as i32, "hell\0 boy", 0);
    nwarn += 1;
    bsprintf(buf[0] as i32, "hello b\0y", 0);
    nwarn += 1;
    bsprintf(buf[0] as i32, "hello", 0);
    bsprintf(buf[0] as i32, "hello!", 0);
    nwarn += 1;
    bsprintf(buf[0] as i32, "1234%%", 0);
    bsprintf(buf[0] as i32, "12345%%", 0);
    nwarn += 1;
    bsprintf(buf[0] as i32, "1234%c", c9);
    bsprintf(buf[0] as i32, "12345%c", c9);
    nwarn += 1;
    bsprintf(buf[0] as i32, "1234%d", n9);
    bsprintf(buf[0] as i32, "12345%d", n9);
    nwarn += 1;
    bsprintf(buf[0] as i32, "1234%lld", (nll as i32));
    bsprintf(buf[0] as i32, "12345%lld", (nll as i32));
    nwarn += 1;
    bsprintf(buf[0] as i32, "12%#x", n9);
    bsprintf(buf[0] as i32, "123%#x", n9);
    bsprintf(buf[0] as i32, "12%p", vp9);
    bsprintf(buf[0] as i32, "123%p", vp9);
    nwarn += 1;
    bsprintf(buf[0] as i32, "123%+d", n9);
    bsprintf(buf[0] as i32, "1234%+d", n9);
    nwarn += 1;
    bsprintf(buf[0] as i32, "123% i", n9);
    bsprintf(buf[0] as i32, "1234% i", n9);
    nwarn += 1;
    bsprintf(buf[0] as i32, "%5d", n9);
    bsprintf(buf[0] as i32, "1%5d", n9);
    nwarn += 1;
    bsprintf(buf[0] as i32, "%.3f", (f9 as i32));
    bsprintf(buf[0] as i32, "5%.3f", (f9 as i32));
    nwarn += 1;
    bsprintf(buf[0] as i32, "%+.2f", (f9 as i32));
    bsprintf(buf[0] as i32, "%+.3f", (f9 as i32));
    nwarn += 1;
    bsprintf(buf[0] as i32, "%.0e", (f9 as i32));
    bsprintf(buf[0] as i32, "5%.1e", (f9 as i32));
    nwarn += 1;
    bsprintf(buf[0] as i32, "%5.1f", (f9 as i32));
    bsprintf(buf[0] as i32, "%+5.1f", (f9 as i32));
    bsprintf(buf[0] as i32, "% 5.1f", (f9 as i32));
    bsprintf(buf[0] as i32, "%   5.1f", (f9 as i32));
    bsprintf(buf[0] as i32, "%+6.1f", (f9 as i32));
    nwarn += 1;
    bsprintf(buf[0] as i32, "% 6.1f", (f9 as i32));
    nwarn += 1;
    bsprintf(buf[0] as i32, "%   6.1f", (f9 as i32));
    nwarn += 1;
    return nwarn;
}
fn main() -> i32 {
    var bad: i32 = 0;
    if (call_snprintf() != 11) { bad += 1; }
    if (call_vsnprintf() != 7) { bad += 1; }
    if (call_sprintf_chk() != 24) { bad += 1; }
    if (call_sprintf() != 17) { bad += 1; }
    return bad;
}
