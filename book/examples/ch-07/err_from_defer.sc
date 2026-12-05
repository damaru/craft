use io = include("std/io.sc");

enum AppErr {
    Io(io.IoErr),
    BadFormat,
}

satisfy ErrFrom(AppErr, io.IoErr) {
    const from_err = (e: io.IoErr) -> AppErr => { return AppErr.Io(e); };
}

fn copy_and_check(src: str, dst: str) -> usize or AppErr {
    const raw = io.read_file(src)?;
    if raw.len == 0 {
        return Err(AppErr.BadFormat);
    }
    defer (e) {
        io.remove_file(dst);
    }
    io.write_file(dst, raw[..])?;
    return Ok(raw.len);
}

fn main() -> i32 {
    const n = copy_and_check("in.txt", "out.txt") or else (e) {
        return 2;
    };
    return n as i32;
}