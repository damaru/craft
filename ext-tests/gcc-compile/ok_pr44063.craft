// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr44063.c
// tags: portable c99 gcc-ext
// c-note: dg option -fpermissive and the eBPF dg-skip dropped.
// c-note: __attribute__((packed)) and ((may_alias)) on the
// c-note: single-field union unaligned_32 have no observable effect
// c-note: here and are dropped. bswap_32 is implicit in C and is
// c-note: declared extern. get_vlc2 falls off the end in C; a return 0
// c-note: is added. nb_bits is dropped (declared, never used). The
// c-note: uninitialised i in decode_bgr_1 is zero-initialised. Pointer
// c-note: arithmetic and the union read are sequenced inside unsafe.
// c-note: table[index][1] through a pointer-to-array is spelled as
// c-note: the flat element 2*index+1 through a cast pointer.
type int8_t = c_schar;
type int16_t = c_short;
type uint8_t = c_uchar;
type uint32_t = c_uint;
union unaligned_32 {
    l: uint32_t
}
fn NEG_USR32(a: uint32_t, s: int8_t) -> uint32_t {
    return a << ((32 - (s as i32)) as usize);
}
struct GetBitContext {
    buffer: ptr const uint8_t,
    buffer_end: ptr const uint8_t,
    index: i32
}
struct VLC {
    table: ptr [2]int16_t
}
extern "C" {
    fn bswap_32(x: uint32_t) -> uint32_t;
}
fn get_vlc2(s: ptr GetBitContext, table: ptr [2]int16_t, bits: i32, max_depth: i32) -> i32 {
    var re_index: c_uint = 0;
    var re_cache: i32 = 0;
    unsafe {
        re_index = ((*s).index) as c_uint;
    }
    {
        var n: i32 = 0;
        var index: uint32_t = NEG_USR32(re_cache as uint32_t, bits as int8_t);
        var flat_idx: uint32_t = (index * (2 as uint32_t)) + (1 as uint32_t);
        unsafe {
            var flat: ptr int16_t = table as ptr int16_t;
            n = flat[flat_idx as usize] as i32;
        }
        if ((max_depth > 1) && (n < 0)) {
            var raw32: uint32_t = 0;
            unsafe {
                var bp: ptr const uint8_t = (*s).buffer;
                var shifted_ptr: ptr const uint8_t = bp + ((re_index >> 3) as usize);
                var up: ptr unaligned_32 = shifted_ptr as ptr unaligned_32;
                raw32 = (*up).l;
            }
            re_cache = (bswap_32(raw32) << ((re_index & 7) as usize)) as i32;
        }
    }
    return 0;
}
struct HYuvContext {
    gb: GetBitContext,
    decorrelate: i32,
    bitstream_bpp: i32,
    temp: [3]ptr uint8_t,
    vlc: [6]VLC
}
fn decode_bgr_1(s: ptr HYuvContext, count: i32, decorrelate: i32, alpha: i32) -> void {
    var i: i32 = 0;
    var gbptr: ptr GetBitContext = null;
    var tbl3: ptr [2]int16_t = null;
    unsafe {
        gbptr = (&(*s).gb) as ptr GetBitContext;
        tbl3 = (*s).vlc[3 as usize].table;
    }
    var code: i32 = get_vlc2(gbptr, tbl3, 11, 1);
    if (code != -1) {
        var tbl0: ptr [2]int16_t = null;
        unsafe {
            tbl0 = (*s).vlc[0 as usize].table;
        }
        var v0: i32 = get_vlc2(gbptr, tbl0, 11, 3);
        unsafe {
            (*s).temp[0 as usize][(4 * i + 0) as usize] = v0 as uint8_t;
        }
        var tbl1: ptr [2]int16_t = null;
        unsafe {
            tbl1 = (*s).vlc[1 as usize].table;
        }
        var v1: i32 = get_vlc2(gbptr, tbl1, 11, 3);
        unsafe {
            (*s).temp[0 as usize][(4 * i + 1) as usize] = v1 as uint8_t;
        }
        var tbl2: ptr [2]int16_t = null;
        unsafe {
            tbl2 = (*s).vlc[2 as usize].table;
        }
        var v2: i32 = get_vlc2(gbptr, tbl2, 11, 3);
        unsafe {
            (*s).temp[0 as usize][(4 * i + 2) as usize] = v2 as uint8_t;
        }
    }
}
fn decode_bgr_bitstream(s: ptr HYuvContext, count: i32) -> void {
    var decor: i32 = 0;
    var bpp: i32 = 0;
    unsafe {
        decor = (*s).decorrelate;
        bpp = (*s).bitstream_bpp;
    }
    if (decor != 0) {
        if (bpp == 24) {
            decode_bgr_1(s, count, 1, 0);
        } else {
            decode_bgr_1(s, count, 1, 1);
        }
    }
}
