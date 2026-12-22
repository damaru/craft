// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20000211-1.c
// tags: portable c89 needs-cpp
// c-note: __SIZE_TYPE__ size_t becomes usize; Bufbyte/Bytecount/Charcount
// c-note: become type aliases. The #if 0 guard around the first padding
// c-note: block is dropped, so that block is unconditional here. The
// c-note: repeated putc/buffer macro expression (with comma and postinc
// c-note: side effects) is factored into doprnt_pad and sequenced. The
// c-note: mask ((1UL << 28) - 1) is folded to 268435455. extern Qnil is an
// c-note: item-level var, read inside unsafe. emacs_doprnt_1 falls off the
// c-note: end in C; a return 0 is added.
type Bufbyte = c_uchar;
type Bytecount = i32;
type Charcount = i32;
type Lisp_Object = i32;
var Qnil: i32 = 0;
fn TRUE_LIST_P(object: Lisp_Object) -> i32 {
    var q: i32 = 0;
    unsafe {
        q = Qnil;
    }
    if (object == q) {
        return 1;
    }
    return 0;
}
struct Lisp_String {
    _size: Bytecount,
    _data: ptr Bufbyte
}
enum lstream_buffering { LSTREAM_LINE_BUFFERED }
struct lstream {
    buffering: lstream_buffering,
    out_buffer: ptr c_uchar,
    out_buffer_size: usize,
    out_buffer_ind: usize,
    byte_count: usize,
    flags: c_long,
    data: [1]c_char
}
type Lstream = lstream;
struct printf_spec { }
union printf_arg { }
struct printf_spec_dynarr { cur: i32 }
struct printf_arg_dynarr { }
extern "C" {
    fn Lstream_fputc(lstr: ptr lstream, ch: c_int) -> void;
    fn Lstream_write(lstr: ptr lstream, s: ptr const Bufbyte, len: Bytecount) -> void;
    fn Lstream_flush_out(lstr: ptr lstream) -> void;
    fn parse_doprnt_spec(s: ptr Bufbyte, len: Bytecount) -> ptr printf_spec_dynarr;
}
fn doprnt_pad(lstr: ptr lstream, pad: Bufbyte, count: i32) -> void {
    var to_add: i32 = count;
    while (to_add > 0) {
        var ind_ge: bool = false;
        unsafe {
            ind_ge = (*lstr).out_buffer_ind >= (*lstr).out_buffer_size;
        }
        if (ind_ge) {
            Lstream_fputc(lstr, pad as c_int);
        } else {
            var cur_ind: usize = 0;
            var flush_now: bool = false;
            unsafe {
                cur_ind = (*lstr).out_buffer_ind;
                (*lstr).out_buffer[cur_ind] = pad;
                (*lstr).out_buffer_ind = cur_ind + 1;
                (*lstr).byte_count += 1;
                flush_now = ((*lstr).buffering == lstream_buffering.LSTREAM_LINE_BUFFERED) && ((*lstr).out_buffer[cur_ind] == '\n' as c_uchar);
            }
            if (flush_now) {
                Lstream_flush_out(lstr);
            }
        }
        to_add -= 1;
    }
}
fn doprnt_1(stream: Lisp_Object, string: ptr const Bufbyte, var len: Bytecount, minlen: Charcount, maxlen: Charcount, minus_flag: i32, zero_flag: i32) -> void {
    var cclen: Charcount = 0;
    var pad: Bufbyte = 0;
    var lstr: ptr lstream = null;
    unsafe {
        lstr = (((stream as c_ulong) & (268435455 as c_ulong)) | (1073741824 as c_ulong)) as ptr lstream;
    }
    cclen = len;
    if (zero_flag != 0) {
        pad = '0' as c_uchar;
    }
    pad = ' ' as c_uchar;
    {
        doprnt_pad(lstr, pad, minlen - cclen);
    }
    if (maxlen >= 0) {
        var shorter: Charcount = cclen;
        if (maxlen <= cclen) {
            shorter = maxlen;
        }
        len = shorter;
    }
    Lstream_write(lstr, string, len);
    if (minlen > cclen && minus_flag != 0) {
        doprnt_pad(lstr, pad, minlen - cclen);
    }
}
fn emacs_doprnt_1(stream: Lisp_Object, var format_nonreloc: ptr const Bufbyte, format_reloc: Lisp_Object, var format_length: Bytecount, nargs: i32, largs: ptr const Lisp_Object) -> Bytecount {
    var specs: ptr printf_spec_dynarr = null;
    var sp: ptr Lisp_String = null;
    unsafe {
        sp = (((format_reloc as c_ulong) & (268435455 as c_ulong)) | (1073741824 as c_ulong)) as ptr Lisp_String;
        format_nonreloc = (*sp)._data as ptr const Bufbyte;
        format_length = (*sp)._size;
    }
    var sptr: ptr Bufbyte = null;
    unsafe {
        sptr = format_nonreloc as ptr Bufbyte;
    }
    specs = parse_doprnt_spec(sptr, format_length);
    var nspecs: i32 = 0;
    unsafe {
        nspecs = (*specs).cur;
    }
    for (var i: i32 = 0; i < nspecs; i += 1) {
        var ch: c_char = 0;
        var pch: ptr const Bufbyte = (&ch) as ptr const Bufbyte;
        doprnt_1(stream, pch, 1, 0, -1, 0, 0);
    }
    return 0;
}
