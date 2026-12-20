// ffi/compress_brotli.sc: optional Brotli compression helper.
//
// SAFETY BOUNDARY: cinclude + unsafe Brotli calls are confined here; the
// safe API copies to/from bounded stack buffers and enforces strict size
// limits (64 KiB) before any C call.
use text = include(std/str.sc);
use enc = cinclude("brotli/encode.h");
use dec = cinclude("brotli/decode.h");

const BROTLI_MAX_IO: usize = 64 * 1024;

pub enum CompressErrKind {
    TooLarge,
    Encode,
    Decode,
}

pub struct CompressErr {
    pub kind: CompressErrKind,
    pub code: i32,
}

pub fn CompressErr.message(self: &CompressErr) -> str(static) {
    match self.kind {
        CompressErrKind.TooLarge => { return "brotli input/output exceeds limit"; }
        CompressErrKind.Encode   => { return "brotli encode failed"; }
        CompressErrKind.Decode   => { return "brotli decode failed"; }
    }
}

pub fn compress(input: []u8, max_out: usize) -> Result(text.String, CompressErr) {
    if input.len > BROTLI_MAX_IO || max_out > BROTLI_MAX_IO {
        return Err(CompressErr { kind: CompressErrKind.TooLarge, code: 0 });
    }
    var bound: usize = 0;
    unsafe { bound = enc.BrotliEncoderMaxCompressedSize(input.len); }
    if bound > max_out || bound > BROTLI_MAX_IO {
        return Err(CompressErr { kind: CompressErrKind.TooLarge, code: 0 });
    }
    var out_buf: [65536]u8;
    var out_len: usize = max_out;
    var rc: c_int = 0;
    unsafe {
        rc = enc.BrotliEncoderCompress(4, 22, 0, input.len,
                                       raw_ptr(input) as ptr const u8,
                                       ^out_len as ptr usize,
                                       ^out_buf[0] as ptr u8);
    }
    if rc != 1 {
        return Err(CompressErr { kind: CompressErrKind.Encode, code: rc as i32 });
    }
    return Ok(text.String.from_bytes(out_buf[0..out_len]));
}

pub fn decompress(input: []u8, max_out: usize) -> Result(text.String, CompressErr) {
    if input.len > BROTLI_MAX_IO || max_out > BROTLI_MAX_IO {
        return Err(CompressErr { kind: CompressErrKind.TooLarge, code: 0 });
    }
    var out_buf: [65536]u8;
    var out_len: usize = max_out;
    var rc: i32 = 0;
    unsafe {
        rc = dec.BrotliDecoderDecompress(input.len,
                                        raw_ptr(input) as ptr const u8,
                                        ^out_len as ptr usize,
                                        ^out_buf[0] as ptr u8) as i32;
    }
    if rc != 1 {
        return Err(CompressErr { kind: CompressErrKind.Decode, code: rc });
    }
    return Ok(text.String.from_bytes(out_buf[0..out_len]));
}
