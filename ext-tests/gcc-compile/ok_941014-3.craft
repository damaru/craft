// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/941014-3.c
// tags: portable c89
// c-note: typedefs are dropped in favour of the underlying types
// c-note: (byte is c_uchar, uint is c_uint, ulong/gs_char is c_ulong,
// c-note: gs_font is struct gs_font_s). goto rdown is a continue of the
// c-note: enclosing loop, goto up is a continue of the while loop,
// c-note: and the do{}while(0) bodies are unwrapped. Field reads
// c-note: through penum/pfont/pdata are inside unsafe. fmt has no zero
// c-note: value (the enum starts at 3) and is initialised to
// c-note: fmap_escape. The implicit-int return gains a return 0.
struct gs_font_s {
    FontType: font_type
}
enum font_type { ft_composite = 0 }
enum fmap_type { fmap_escape = 3, fmap_shift = 8 }
struct gx_font_stack_item_s {
    font: ptr gs_font_s
}
struct gx_font_stack_s {
    items: [6]gx_font_stack_item_s
}
struct gs_show_enum_s {
    fstack: gx_font_stack_s
}
struct gs_type0_data_s {
    FMapType: fmap_type
}
fn gs_type0_next_char(penum: ptr gs_show_enum_s) -> i32 {
    var p: ptr const c_uchar = null;
    var fdepth: i32 = 0;
    var pfont: ptr gs_font_s = null;
    var pdata: ptr gs_type0_data_s = null;
    var fidx: c_uint = 0;
    var chr: c_ulong = 0;
    var cond: bool = false;
    unsafe {
        cond = ((*pfont).FontType == font_type.ft_composite);
    }
    while (cond) {
        var fmt: fmap_type = fmap_type.fmap_escape;
        match (fmt) {
            fmap_type.fmap_shift => {
                unsafe {
                    p = p + 1;
                }
                continue;
            }
            default => { }
        }
        break;
    }
    while (fdepth > 0) {
        var fmt2: fmap_type = fmap_type.fmap_escape;
        unsafe {
            fmt2 = (*pdata).FMapType;
        }
        match (fmt2) {
            fmap_type.fmap_escape => {
                unsafe {
                    p = p + 1;
                    fidx = (*p) as c_uint;
                }
                if (((fidx as c_ulong) == chr) && (fdepth > 1)) {
                    continue;
                }
                fdepth -= 1;
            }
            default => {
                continue;
            }
        }
        break;
    }
    while (true) {
        unsafe {
            pfont = (*penum).fstack.items[fdepth as usize].font;
        }
        var done: bool = false;
        unsafe {
            done = ((*pfont).FontType != font_type.ft_composite);
        }
        if (done) {
            break;
        }
    }
    return 0;
}
