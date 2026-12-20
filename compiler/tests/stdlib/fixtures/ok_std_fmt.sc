// Runtime test for std/fmt: integer/string formatting, width/fill/alignment,
// flags and prefixes, format_len/format_to_str, and the str/io printing path.
use io = include(std/io.sc);
use fmt = include(std/fmt.sc);
use rw = include(std/rw.sc);
use text = include(std/str.sc);

fn show_line(buf: [64]u8, n: usize) -> void {
    io.println(str.from_bytes(buf[0..n]));
}

fn main() -> i32 {
    var out: [64]u8;

    // Safe integer printing through String.format + io.println (the str/io path).
    const base: i32 = 40;
    const total: i32 = base + 2;
    const s: text.String = text.String.format(&total);
    io.println(s.as_str());

    // Default slice formatting and format_len.
    const n0 = fmt.format_to_slice(^out[..], &total) or else (e) { const _ = e; return 1; };
    if n0 != 2 || out[0] != 52 || out[1] != 50 { return 2; }
    if fmt.format_len(&12345) != 5 { return 3; }
    const min_i64: i64 = -9223372036854775807 - 1;
    if fmt.format_len(&min_i64) != 20 { return 4; }
    const nmin = fmt.format_to_slice(^out[..], &min_i64) or else (e) { const _ = e; return 5; };
    if nmin != 20 { return 6; }
    show_line(out, nmin);

    // Width and alignment: numeric right (default), left, and centered text.
    const neg: i32 = -42;
    const sr: fmt.FmtSpec = fmt.FmtSpec.of(fmt.FmtKind.Display).with_width(6);
    const nr = fmt.format_to_slice_with(^out[..], &neg, sr) or else (e) { const _ = e; return 7; };
    show_line(out, nr);

    const sl: fmt.FmtSpec = fmt.FmtSpec.of(fmt.FmtKind.Display)
        .with_width(6).with_fill('.', fmt.Align.Left);
    const nl = fmt.format_to_slice_with(^out[..], &neg, sl) or else (e) { const _ = e; return 8; };
    show_line(out, nl);

    const sc: fmt.FmtSpec = fmt.FmtSpec.of(fmt.FmtKind.Display)
        .with_width(6).with_fill('_', fmt.Align.Center);
    const nc = fmt.format_to_slice_with(^out[..], &"ab", sc) or else (e) { const _ = e; return 9; };
    show_line(out, nc);

    // Flags: plus, alternate prefixes, upper/lower hex, zero padding, binary, octal.
    const sp: fmt.FmtSpec = fmt.FmtSpec.of(fmt.FmtKind.Display)
        .with_flags(true, false, false);
    const np = fmt.format_to_slice_with(^out[..], &7, sp) or else (e) { const _ = e; return 10; };
    show_line(out, np);

    const mask: u32 = 255;
    const sh: fmt.FmtSpec = fmt.FmtSpec.of(fmt.FmtKind.LowerHex)
        .with_width(8).with_flags(false, true, true);
    const nh = fmt.format_to_slice_with(^out[..], &mask, sh) or else (e) { const _ = e; return 11; };
    show_line(out, nh);

    const su: fmt.FmtSpec = fmt.FmtSpec.of(fmt.FmtKind.UpperHex)
        .with_flags(false, true, false);
    const nu = fmt.format_to_slice_with(^out[..], &mask, su) or else (e) { const _ = e; return 12; };
    show_line(out, nu);

    const sb: fmt.FmtSpec = fmt.FmtSpec.of(fmt.FmtKind.Binary)
        .with_width(10).with_flags(false, true, false);
    const small: u8 = 5;
    const nb = fmt.format_to_slice_with(^out[..], &small, sb) or else (e) { const _ = e; return 13; };
    show_line(out, nb);

    const so: fmt.FmtSpec = fmt.FmtSpec.of(fmt.FmtKind.Octal)
        .with_flags(false, true, false);
    const no = fmt.format_to_slice_with(^out[..], &small, so) or else (e) { const _ = e; return 14; };
    show_line(out, no);

    // format_to_str returns the written prefix as a str.
    var buf: [16]u8;
    const rs: str = fmt.format_to_str(^buf[..], &99) or else (e) { const _ = e; return 15; };
    io.println(rs);

    // Direct fmt.write to a stdio writer through the Writer trait object.
    var stdout: io.Stdout = io.stdout();
    match fmt.write(^stdout, &1234) {
        Ok(_) => { }
        Err(_) => { return 16; }
    }
    match fmt.write(^stdout, &"\n") {
        Ok(_) => { }
        Err(_) => { return 17; }
    }

    // Writer payloads: SliceWriter through format_to_slice_with (covered above).
    var quick = rw.SliceWriter.new(^buf[0..8]);
    match fmt.write(^quick, &12) {
        Ok(_) => { }
        Err(_) => { return 18; }
    }
    if quick.len() != 2 { return 19; }
    return 0;
}
