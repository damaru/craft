// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr125291.c
// tags: portable c89 needs-libc gcc-ext
// c-note: [[gnu::noipa]] is dropped; __builtin_trap becomes abort.
// c-note: flagbyte is zero-initialised (the C code reads it only after
// c-note: assigning it when flagbits runs out). The postincrement in the
// c-note: archive_le16dec_p index is sequenced explicitly. All file-scope
// c-note: var accesses are inside unsafe.
extern "C" {
    fn abort() -> void;
}
var buf: [1111]c_char = [0, ..];
var archive_le16dec_filename: ptr c_char = null;
var archive_le16dec_end: c_uint = 0;
var archive_le16dec_fn_end: c_uint = 0;
var archive_le16dec_filename_size: c_uint = 0;
var archive_le16dec_offset: c_uint = 0;
var archive_le16dec_p: [2]c_char = [21 as c_char, 127 as c_char];
fn archive_le16dec() -> void {
    unsafe {
        archive_le16dec_filename_size = (archive_le16dec_filename_size as c_short) as c_uint;
        var flagbits: c_uchar = 0;
        var flagbyte: c_uchar = 0;
        archive_le16dec_end = archive_le16dec_filename_size;
        archive_le16dec_fn_end = archive_le16dec_filename_size * 2;
        archive_le16dec_filename_size = 0;
        flagbits = 0;
        while (archive_le16dec_offset < archive_le16dec_end && archive_le16dec_filename_size < archive_le16dec_fn_end) {
            if (flagbits == 0) {
                flagbyte = archive_le16dec_p[archive_le16dec_offset as usize] as c_uchar;
                archive_le16dec_offset += 1;
                flagbits = 8;
            }
            flagbits -= 2;
            if ((((flagbyte as i32) >> (flagbits as i32)) & 3) == 0) {
                archive_le16dec_filename_size += 1;
            }
        }
    }
}
fn main() -> i32 {
    unsafe {
        archive_le16dec_filename_size = 2;
        archive_le16dec_filename = (&buf[0]) as ptr c_char;
    }
    archive_le16dec();
    var sz: c_uint = 0;
    unsafe {
        sz = archive_le16dec_filename_size;
    }
    if (sz != 1) { abort(); }
    return 0;
}
