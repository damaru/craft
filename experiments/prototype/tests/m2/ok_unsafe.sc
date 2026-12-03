// ok: unsafe declarations, calls in unsafe blocks, raw pointers. An unsafe fn body is checked like
// any other code: its unsafe operations are written in unsafe blocks (spec 12.2, R6-08).
unsafe fn raw_read(p: ptr u8) -> u8;

unsafe fn raw_next(p: ptr u8) -> ptr u8 {
    unsafe {
        return p + 1;
    }
}

unsafe fn first_byte(p: ptr u8) -> u8 {
    unsafe {
        return raw_read(p);
    }
}

fn safe_peek(p: ptr u8) -> u8 {
    var out: u8 = 0;
    unsafe {
        out = *p;
        out = raw_read(raw_next(p));
    }
    return out;
}

fn is_null(p: ptr u8) -> bool {
    return p == null;
}

fn make_null() -> ptr u8 {
    return null;
}

fn main() -> void {
    var got: u8 = 0;
    unsafe {
        got = first_byte(make_null());
    }
    const z: bool = is_null(make_null());
}
