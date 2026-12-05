enum ParseErr {
    Empty,
    BadDigit,
    Overflow,
}

fn parse_u16(s: str) -> u16 or ParseErr {
    if s.len == 0 {
        return Err(ParseErr.Empty);
    }
    var acc: u32 = 0;
    for b in s {
        if b < '0' || b > '9' {
            return Err(ParseErr.BadDigit);
        }
        acc = acc * 10 + ((b - '0') as u32);
        if acc > 65535 {
            return Err(ParseErr.Overflow);
        }
    }
    return Ok(acc as u16);
}

fn load_port(s: str) -> u16 or ParseErr {
    const p = parse_u16(s)?;
    return Ok(p);
}

fn main() -> i32 {
    const port = load_port("8080") or 80;
    const alt = load_port("bad") or else (e) {
        return 1;
    };
    return (port + alt) as i32;
}