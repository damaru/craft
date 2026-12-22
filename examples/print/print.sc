// print.sc: a 100% safe, standalone generic print macro as a compile-time
// function (spec 3.5, Q48).
//
// `print(xs...)` is built with `meta.Tokens` and `meta.block!`.  Each argument
// is specialized at compile time with `meta.type_of` / `meta.type_name`: the
// macro emits the matching scalar helper for every integer width, floats,
// `bool`, `char`, `str` or `String`, and emits the space separators itself at
// compile time.  Output goes to `stdout` through the plain `rw.Writer`
// interface (`io.Stdout`), so the whole example is safe SafeC: no `unsafe`,
// no `cinclude`, and no use of the formatting module.

use io = include(std/io.sc);
use meta = include(std/meta.sc);
use rw = include(std/rw.sc);

fn write_bytes(w: mut(io.Stdout), b: []u8) -> void {
    const _ = rw.write_all(w, b);
}

fn write_text(w: mut(io.Stdout), s: str) -> void {
    const _ = rw.write_str(w, s);
}

fn print_space(w: mut(io.Stdout)) -> void {
    write_text(w, " ");
}

fn print_newline(w: mut(io.Stdout)) -> void {
    write_text(w, "\n");
}

fn print_bool(w: mut(io.Stdout), v: bool) -> void {
    if v { write_text(w, "true"); } else { write_text(w, "false"); }
}

fn print_str(w: mut(io.Stdout), s: str) -> void {
    write_text(w, s);
}

fn print_u64(w: mut(io.Stdout), v: u64) -> void {
    var buf: [24]u8;
    var i: usize = 24;
    var x: u64 = v;
    if x == 0 {
        i = i - 1;
        buf[i] = 48;
    }
    while x > 0 {
        i = i - 1;
        buf[i] = (48 + (x % 10)) as u8;
        x = x / 10;
    }
    write_bytes(w, buf[i..24]);
}

fn print_i64(w: mut(io.Stdout), v: i64) -> void {
    const neg: bool = v < 0;
    var x: u64 = if neg { 0 - (v as u64) } else { v as u64 };
    var buf: [24]u8;
    var i: usize = 24;
    if x == 0 {
        i = i - 1;
        buf[i] = 48;
    }
    while x > 0 {
        i = i - 1;
        buf[i] = (48 + (x % 10)) as u8;
        x = x / 10;
    }
    if neg {
        i = i - 1;
        buf[i] = 45;
    }
    write_bytes(w, buf[i..24]);
}

fn print_f64(w: mut(io.Stdout), v: f64) -> void {
    if v != v {
        write_text(w, "nan");
        return;
    }
    var x: f64 = v;
    if x < 0.0 {
        write_text(w, "-");
        x = 0.0 - x;
    }
    var ip: u64 = x as u64;
    const frac_total: f64 = x - (ip as f64);
    var frac: f64 = frac_total;
    print_u64(w, ip);
    var digits: [6]u8;
    var i: usize = 0;
    while i < 6 {
        frac = frac * 10.0;
        const d: u8 = (frac as u64) as u8;
        digits[i] = 48 + d;
        frac = frac - (d as f64);
        i = i + 1;
    }
    var k: usize = 6;
    while k > 0 && digits[k - 1] == 48 {
        k = k - 1;
    }
    if k > 0 {
        write_text(w, ".");
        write_bytes(w, digits[0..k]);
    }
}

fn print_char(w: mut(io.Stdout), c: char) -> void {
    const cp: u32 = c as u32;
    var buf: [4]u8;
    var n: usize = 0;
    if cp < 0x80 {
        buf[0] = cp as u8;
        n = 1;
    } else if cp < 0x800 {
        buf[0] = (0xC0 | (cp >> 6)) as u8;
        buf[1] = (0x80 | (cp & 0x3F)) as u8;
        n = 2;
    } else if cp < 0x10000 {
        buf[0] = (0xE0 | (cp >> 12)) as u8;
        buf[1] = (0x80 | ((cp >> 6) & 0x3F)) as u8;
        buf[2] = (0x80 | (cp & 0x3F)) as u8;
        n = 3;
    } else {
        buf[0] = (0xF0 | (cp >> 18)) as u8;
        buf[1] = (0x80 | ((cp >> 12) & 0x3F)) as u8;
        buf[2] = (0x80 | ((cp >> 6) & 0x3F)) as u8;
        buf[3] = (0x80 | (cp & 0x3F)) as u8;
        n = 4;
    }
    write_bytes(w, buf[0..n]);
}

comptime fn is_signed_name(n: str(static)) -> bool {
    if n == "i8" || n == "i16" || n == "i32" || n == "i64" || n == "isize" { return true; }
    if n == "c_int" || n == "c_short" || n == "c_long" || n == "c_longlong" { return true; }
    if n == "c_schar" || n == "c_int8_t" || n == "c_int16_t" || n == "c_int32_t" { return true; }
    if n == "c_int64_t" || n == "c_intptr_t" || n == "c_ssize_t" { return true; }
    return false;
}

comptime fn is_unsigned_name(n: str(static)) -> bool {
    if n == "u8" || n == "u16" || n == "u32" || n == "u64" || n == "usize" { return true; }
    if n == "c_uint" || n == "c_ushort" || n == "c_ulong" || n == "c_ulonglong" { return true; }
    if n == "c_uchar" || n == "c_uint8_t" || n == "c_uint16_t" || n == "c_uint32_t" { return true; }
    if n == "c_uint64_t" || n == "c_uintptr_t" || n == "c_size_t" { return true; }
    return false;
}

comptime fn print(xs: ...expr) -> stmt {
    const out: token = quote { out };
    var calls = meta.Tokens.new();
    var need_space: bool = false;
    for x in xs {
        if need_space {
            calls.push(quote { print_space(^$out); });
        }
        need_space = true;
        const T: type = meta.type_of(x);
        const tn: str(static) = meta.type_name(T);
        if tn == "bool" {
            calls.push(quote { print_bool(^$out, $x); });
        } else if tn == "char" {
            calls.push(quote { print_char(^$out, $x); });
        } else if tn == "str" {
            calls.push(quote { print_str(^$out, $x); });
        } else if tn == "String" {
            calls.push(quote { print_str(^$out, ($x).as_str()); });
        } else if tn == "f32" || tn == "f64" {
            calls.push(quote { print_f64(^$out, ($x) as f64); });
        } else if is_signed_name(tn) {
            calls.push(quote { print_i64(^$out, ($x) as i64); });
        } else if is_unsigned_name(tn) {
            calls.push(quote { print_u64(^$out, ($x) as u64); });
        } else {
            error(meta.concat("print: unsupported type ", tn));
        }
    }
    return meta.block! {
        var $out = io.stdout();
        $calls
        print_newline(^$out);
    };
}

fn main() -> void {
    const base: i32 = 40;
    var total: i32 = base + 2;
    print(total);
    print(7);
    total = total * 2;
    print(total);
    print(-128 as i8, 255 as u8, -32768 as i16, 65535 as u16);
    print(-2147483648 as i32, 4294967295 as u32);
    print(-9223372036854775807 as i64, 18446744073709551615 as u64);
    print(1.5 as f32, 2.5 as f64, true, false, 'A', 'λ');
    print("fully", "generic", "print");
}
