// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20090907-1.c
// tags: portable c89 gcc-ext needs-libc
// c-note: the u8/u16/uint32_t typedefs are spelled with the c_* types
// c-note: directly (u8/u32 as names collide with prelude types). The
// c-note: always_inline/pure attributes and the GNU statement
// c-note: expression in bfin_dspid are dropped; it returns 0.
// c-note: Undefined structs module/device/platform_device get empty
// c-note: definitions, the empty anonymous union in struct page is
// c-note: dropped, extern globals become zero-filled var globals, and
// c-note: __builtin_abort becomes a libc abort call. calc_cksum
// c-note: parameters start/end are renamed start_i/end_i (start is
// c-note: reserved in SafeC). load_waveform
// c-note: falls off the end in C; a return 0 is added.
use via = cinclude("stdlib.h");
struct platform_device {
}
struct module {
}
struct device {
}
struct list_head {
    next: ptr list_head,
    prev: ptr list_head
}
struct page {
    lru: list_head
}
struct device_driver {
    name: ptr const c_char,
    owner: ptr module
}
struct fb_info {
    dev: ptr device
}
struct platform_driver {
    probe: (ptr platform_device) -> i32,
    remove: (ptr platform_device) -> i32,
    driver: device_driver
}
struct firmware {
    size: c_ulong,
    data: ptr const c_uchar
}
struct metronomefb_par {
    info: ptr fb_info
}
struct waveform_hdr {
    trc: c_uchar
}
var wfm_hdr: ptr waveform_hdr = null;
var wmta: i32 = 0;
var fw_entry: ptr firmware = null;
var par: ptr metronomefb_par = null;
fn bfin_dspid() -> c_uint {
    return 0;
}
fn calc_cksum(start_i: i32, end_i: i32, mem: ptr c_uchar) -> c_uchar {
    var tmp: c_uchar = 0;
    for (var i: i32 = start_i; i < end_i; i += 1) {
        var mv: i32 = 0;
        unsafe {
            mv = mem[i as usize] as i32;
        }
        tmp = ((tmp as i32) + mv) as c_uchar;
    }
    return tmp;
}
fn load_waveform(mem: ptr c_uchar, size: c_ulong, m: i32, t: i32, par: ptr metronomefb_par) -> i32 {
    var tta: i32 = 0;
    var trn: i32 = 0;
    var cksum: c_uchar = 0;
    var cksum_idx: i32 = 0;
    var dev: ptr device = null;
    unsafe {
        dev = (*(*par).info).dev;
    }
    var trc_v: c_uchar = 0;
    unsafe {
        trc_v = (*wfm_hdr).trc;
    }
    var lim: i32 = (sizeof(waveform_hdr) + (trc_v as usize)) as i32;
    for (var i: i32 = 0; i <= lim; i += 1) {
        var mv: i32 = 0;
        unsafe {
            mv = mem[i as usize] as i32;
        }
        if (mv > t) {
            trn = i - (sizeof(waveform_hdr) as i32) - 1;
        }
    }
    var wm: i32 = 0;
    unsafe {
        wm = wmta;
    }
    var mp: ptr c_uchar = null;
    unsafe {
        mp = mem + ((wm as usize) + ((m * 4) as usize));
        tta = ((*mp) as i32) & 16777215;
    }
    cksum_idx = tta + trn * 4 + 3;
    cksum = calc_cksum(cksum_idx - 3, cksum_idx, mem);
    var cmv: c_uchar = 0;
    unsafe {
        cmv = mem[cksum_idx as usize];
    }
    if (cksum != cmv) {
        via.abort();
    }
    return 0;
}
fn metronomefb_probe(dev: ptr platform_device) -> i32 {
    var data: ptr const c_uchar = null;
    var sz: c_ulong = 0;
    var par_local: ptr metronomefb_par = null;
    unsafe {
        data = (*fw_entry).data;
        sz = (*fw_entry).size;
        par_local = par;
    }
    var mp: ptr c_uchar = null;
    unsafe {
        mp = data as ptr c_uchar;
    }
    return load_waveform(mp, sz, 3, 31, par_local);
}
