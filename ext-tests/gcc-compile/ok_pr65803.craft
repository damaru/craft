// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr65803.c
// tags: portable c89
// c-note: __uint8_t, uint8_t and u8_t map to c_uchar. ip_addr_t is an
// c-note: incomplete type in C, so it gets a dummy-field definition. The
// c-note: uninitialised locals rp, ap, i start at null or zero. len++ is
// c-note: sequenced through a temp. A return buf is added on the
// c-note: fall-through path, where C falls off the end. The
// c-note: -fno-strict-overflow option has no check-mode effect and is
// c-note: dropped.
type u8_t = c_uchar;
struct ip_addr {
    x: i32
}
type ip_addr_t = ip_addr;
fn ipaddr_ntoa_r(addr: ptr ip_addr_t, buf: ptr c_char, buflen: i32) -> ptr c_char {
    var inv: [3]c_char = [0, ..];
    var rp: ptr c_char = null;
    var ap: ptr u8_t = null;
    var n: u8_t = 0 as u8_t;
    var i: u8_t = 0 as u8_t;
    var len: i32 = 0;
    while (n < (4 as u8_t)) {
        while (true) {
            var done1: bool = false;
            unsafe {
                if (*ap == (0 as u8_t)) {
                    done1 = true;
                }
            }
            if (done1) {
                break;
            }
        }
        while (true) {
            var oldi: u8_t = i;
            i = (i - (1 as u8_t));
            if (oldi == (0 as u8_t)) {
                break;
            }
            var full: bool = false;
            if (len >= buflen) {
                full = true;
            }
            len = len + 1;
            if (full) {
                return null;
            }
            unsafe {
                *rp = inv[oldi as usize];
                rp = rp + 1;
            }
        }
        unsafe {
            ap = ap + 1;
        }
        n = n + (1 as u8_t);
    }
    return buf;
}
