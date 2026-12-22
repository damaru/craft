// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20010910-1.c
// tags: portable c89 needs-libc
// c-note: the pointer parameter of epic_init_ring is copied to a local
// c-note: pointer before field writes; static check_rx_ring becomes a const.
extern "C" {
    fn abort() -> void;
}
struct EpicRxDesc { next: c_uint }
struct EpicPrivate { rx_ring: ptr EpicRxDesc, rx_skbuff: [5]c_uint }
const check_rx_ring: [5]i32 = [12, 14, 16, 18, 10];

fn epic_init_ring(ep: ptr EpicPrivate) -> void {
    var q: ptr EpicPrivate = ep;
    unsafe {
        var i: i32 = 0;
        while i < 5 {
            (*q).rx_ring[i as usize].next = (10 + (i + 1) * 2) as c_uint;
            (*q).rx_skbuff[i as usize] = 0 as c_uint;
            i += 1;
        }
        (*q).rx_ring[(i - 1) as usize].next = 10 as c_uint;
    }
}

fn main() -> i32 {
    var ep: EpicPrivate = EpicPrivate { rx_ring: null, rx_skbuff: [0 as c_uint, ..] };
    var rx_ring: [5]EpicRxDesc = [EpicRxDesc { next: 0 as c_uint }, ..];
    for (var i: i32 = 0; i < 5; i += 1) {
        rx_ring[i as usize].next = 0 as c_uint;
        ep.rx_skbuff[i as usize] = 5 as c_uint;
    }
    ep.rx_ring = (&rx_ring[0]) as ptr EpicRxDesc;
    epic_init_ring((&ep) as ptr EpicPrivate);
    for (var i2: i32 = 0; i2 < 5; i2 += 1) {
        if rx_ring[i2 as usize].next != (check_rx_ring[i2 as usize] as c_uint) {
            abort();
        }
        if ep.rx_skbuff[i2 as usize] != (0 as c_uint) {
            abort();
        }
    }
    return 0;
}
