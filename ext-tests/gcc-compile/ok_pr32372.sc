// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr32372.c
// tags: portable c89
// c-note: avctx->priv_data (void *) is cast to MpegEncContext *
// c-note: inside unsafe; the flag ternaries and the || assignment
// c-note: to h263_aic are sequenced inside unsafe.
struct AVCodecContext {
    flags: i32,
    priv_data: ptr void,
    codec_name: [32]c_char
}
struct MpegEncContext {
    obmc: i32,
    umvplus: i32,
    h263_aic: i32
}
fn MPV_encode_init(avctx: ptr AVCodecContext) -> void {
    var s: ptr MpegEncContext = null;
    unsafe {
        s = (*avctx).priv_data as ptr MpegEncContext;
        if (((*avctx).flags & 0x02000000) != 0) {
            (*s).umvplus = 1;
        } else {
            (*s).umvplus = 0;
        }
        if (((*avctx).flags & 0x01000000) != 0) {
            (*s).h263_aic = 1;
        } else {
            (*s).h263_aic = 0;
        }
        if (((*s).obmc != 0) || ((*s).umvplus != 0)) {
            (*s).h263_aic = 1;
        } else {
            (*s).h263_aic = 0;
        }
    }
}
