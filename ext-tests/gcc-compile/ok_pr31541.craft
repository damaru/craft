// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr31541.c
// tags: portable c89
// c-note: the 8-bit bit-field sense_data_len is a plain c_uchar
// c-note: field; the first data byte is that field (the field is
// c-note: the whole byte), read through a ptr c_uchar inside
// c-note: unsafe. md is zero-initialized.
type Uchar = c_uchar;
struct scsi_mode_header {
    sense_data_len: c_uchar
}
fn f() -> i32 {
    var md: scsi_mode_header = scsi_mode_header { sense_data_len: 0 as c_uchar };
    unsafe {
        var p: ptr Uchar = (&md) as ptr Uchar;
        return (*p) as i32;
    }
}
