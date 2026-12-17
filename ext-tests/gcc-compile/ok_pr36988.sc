// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr36988.c
// tags: portable c89
// c-note: volatile on word0 is dropped. The (MAILBOX_t *) cast of &word0
// c-note: and the (*(unsigned int *) mb) read are inside unsafe.
struct MAILBOX_s { mbxCommand: c_uchar }
type MAILBOX_t = MAILBOX_s;
extern "C" {
    fn __writel(v: c_uint) -> void;
}
fn lpfc_sli_brdrestart() -> void {
    var word0: c_uint = 0;
    var mb: ptr MAILBOX_s = null;
    var wv: c_uint = 0;
    unsafe {
        mb = (&word0) as ptr MAILBOX_s;
        (*mb).mbxCommand = 26 as c_uchar;
        wv = *(mb as ptr c_uint);
    }
    __writel(wv);
}
