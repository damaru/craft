// Runtime test for std/time: Duration arithmetic, constants and SystemTime.
use t = include(std/time.sc);

pub fn main() -> i32 {
    const d = t.Duration.from_ms(1500);
    if d.as_secs() != 1 { return 1; }
    if d.subsec_nanos() != 500000000 { return 2; }
    if d.as_ms() != 1500 { return 3; }
    if d.as_ms_ceil() != 1500 { return 4; }

    const d2 = t.Duration.from_ms(250);
    const sum = d.checked_add(&d2) or else { return 5; };
    if sum.as_ms() != 1750 { return 6; }
    const diff = sum.checked_sub(&d) or else { return 7; };
    if diff.as_ms() != 250 { return 8; }

    if !t.ZERO.is_zero() { return 9; }
    if t.MAX.as_secs() < 100 { return 10; }
    if t.UNIX_EPOCH.unix_secs() != 0 { return 11; }

    const st = t.SystemTime.from_unix(100, 0) or else (e) { return 12; };
    if st.unix_secs() != 100 { return 13; }
    if st.unix_ms() != 100000 { return 14; }

    const bad = t.Duration.new(1, 1000000000);
    match bad {
        Ok(_) => { return 15; }
        Err(_) => { }
    }
    const ok = t.Duration.new(2, 3) or else { return 16; };
    if ok.as_secs() != 2 || ok.subsec_nanos() != 3 { return 17; }
    return 0;
}
