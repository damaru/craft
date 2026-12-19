// Shared emit fixture: decimal and string output through a hand-declared
// POSIX write(2); no C header is included.

unsafe fn write(fd: c_int, buf: ptr const void, n: usize) -> c_ssize;

fn out_bytes(p: ptr const u8, n: usize) -> void {
    var done: usize = 0;
    while done < n {
        var got: c_ssize = 0;
        unsafe {
            got = write(1 as c_int, (p + done) as ptr const void, n - done);
        }
        if got <= 0 {
            return;
        }
        done = done + (got as usize);
    }
}

pub fn out_str(s: str) -> void {
    unsafe {
        out_bytes(raw_ptr(s) as ptr const u8, s.len);
    }
}

pub fn out_u64(v: u64) -> void {
    var buf: [20]u8 = [0, ..];
    var n: usize = 0;
    var x: u64 = v;
    if x == 0 {
        buf[0] = 48;
        n = 1;
    } else {
        while x > 0 {
            n = n + 1;
            buf[20 - n] = (48 + (x % 10)) as u8;
            x = x / 10;
        }
    }
    unsafe {
        out_bytes(raw_ptr(buf) + (20 - n), n);
    }
}

pub fn out_i64(v: i64) -> void {
    if v < 0 {
        const minus: [1]u8 = [45];
        unsafe {
            out_bytes(raw_ptr(minus), 1);
        }
        out_u64(0 - (v as u64));
    } else {
        out_u64(v as u64);
    }
}
