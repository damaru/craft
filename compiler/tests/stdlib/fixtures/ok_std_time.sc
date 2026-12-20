// Runtime test for std/time: Duration arithmetic and conversions, constants,
// SystemTime conversions, Instant/SystemTime clocks, and RFC-3339 parsing.
use t = include(std/time.sc);
use io = cinclude("stdio.h");

pub fn main() -> i32 {
    const d = t.Duration.from_ms(1500);
    if d.as_secs() != 1 { return 1; }
    if d.subsec_nanos() != 500000000 { return 2; }
    if d.as_ms() != 1500 { return 3; }
    if d.as_ms_ceil() != 1500 { return 4; }
    if d.as_nanos() != 1500000000 { return 5; }

    const d2 = t.Duration.from_ms(250);
    const sum = d.checked_add(&d2) or else { return 6; };
    if sum.as_ms() != 1750 { return 7; }
    const diff = sum.checked_sub(&d) or else { return 8; };
    if diff.as_ms() != 250 { return 9; }
    const too_much = t.Duration.from_ms(1);
    const sub_ok = d2.checked_sub(&too_much) or else { return 10; };
    if sub_ok.as_ms() != 249 { return 11; }
    match t.ZERO.checked_sub(&too_much) { Some(_) => { return 12; } None => { } }
    if t.ZERO.is_zero() == false { return 13; }
    if !t.ZERO.is_zero() { return 12; }
    if t.ZERO.sat_sub(&too_much).is_zero() == false { return 13; }
    if !t.ZERO.sat_sub(&too_much).is_zero() { return 14; }
    if t.MAX.as_secs() < 100 { return 15; }

    // From nanos with a fractional millisecond rounds up only for as_ms_ceil.
    const d3 = t.Duration.from_nanos(1500000001);
    if d3.as_ms() != 1500 { return 16; }
    if d3.as_ms_ceil() != 1501 { return 17; }

    if t.UNIX_EPOCH.unix_secs() != 0 { return 18; }
    const st = t.SystemTime.from_unix(100, 250000000) or else (e) { return 19; };
    if st.unix_secs() != 100 { return 20; }
    if st.unix_ms() != 100250 { return 21; }
    const bad = t.SystemTime.from_unix(1, 1000000000);
    match bad { Ok(_) => { return 22; } Err(_) => { } }
    const ok = t.Duration.new(2, 3) or else { return 23; };
    if ok.as_secs() != 2 || ok.subsec_nanos() != 3 { return 24; }
    match t.Duration.new(1, 1000000000) { Ok(_) => { return 25; } Err(_) => { } }

    // RFC-3339 parse with a leap day and a negative offset.
    const dt = t.DateTime.parse_rfc3339("2024-02-29T12:34:56Z") or else (e) { return 26; };
    if dt.year != 2024 || dt.month != 2 || dt.day != 29 { return 27; }
    if dt.hour != 12 || dt.minute != 34 || dt.second != 56 { return 28; }
    dt.validate() or else (e) { return 29; };
    const off = dt.with_offset(-300) or else (e) { return 30; };
    if off.offset_min != -300 { return 31; }
    match t.DateTime.parse_rfc3339("2024-13-01T00:00:00Z") { Ok(_) => { return 32; } Err(_) => { } }

    // Binding-backed clocks: call both and check basic invariants.
    const i0 = t.Instant.now();
    const i1 = t.Instant.now();
    const _ = i0.duration_since(&i1);
    const _ = i1.duration_since(&i0);
    const wall = t.SystemTime.now();
    if wall.unix_secs() <= 0 { return 33; }
    const _ = t.cpu_time();

    unsafe { io.printf("time ok %llu %llu %d %d %lld\n",
                       d3.as_ms() as u64, d3.as_ms_ceil() as u64,
                       dt.year, off.offset_min as i32, st.unix_ms()); }
    return 0;
}
