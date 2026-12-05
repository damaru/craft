use io = include(std/io.sc);
use fs = include(std/fs.sc);
use rw = include(std/rw.sc);

enum AppErr {
    Io(rw.IoErr),
    BadFormat,
}

satisfy ErrFrom(AppErr, rw.IoErr) {
    const from_err = (e: rw.IoErr) -> AppErr => AppErr.Io(e);
}

fn copy_and_check(src: str, dst: str) -> usize or AppErr {
    const raw = io.read_file(src)?;
    if raw.len() == 0 {
        return Err(AppErr.BadFormat);
    }
    defer (e) {
        fs.remove_file(dst);
    }
    io.write_file(dst, raw[..])?;
    return Ok(raw.len());
}

fn main() -> i32 {
    const n = copy_and_check("in.txt", "out.txt") or else (e) {
        return 2;
    };
    return n as i32;
}
