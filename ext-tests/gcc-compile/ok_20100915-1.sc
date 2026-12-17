// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20100915-1.c
// tags: portable c89 gcc-ext needs-libc
// c-note: typedefs __u32/__be32 and the journal_t alias are spelled
// c-note: with the c_uint/struct names directly; the identity casts
// c-note: through them are dropped. printk becomes a plain fn taking
// c-note: its format as a str (the variadic tail is unused and dropped,
// c-note: as are the always_inline/cold attributes). struct
// c-note: buffer_head gets an empty definition and buffer_uptodate is
// c-note: an extern "C" declaration. The goto out paths become a
// c-note: failed flag sequenced through the same checks.
struct buffer_head {
}
struct journal_header_s {
    h_magic: c_uint,
    h_blocktype: c_uint,
    h_sequence: c_uint
}
struct journal_superblock_s {
    s_header: journal_header_s,
    s_blocksize: c_uint,
    s_maxlen: c_uint
}
struct journal_s {
    j_sb_buffer: ptr buffer_head,
    j_superblock: ptr journal_superblock_s,
    j_format_version: i32,
    j_blocksize: i32,
    j_maxlen: c_uint
}
extern "C" {
    fn buffer_uptodate(bh: ptr buffer_head) -> i32;
}
fn printk(s: str) -> i32 {
    return 0;
}
fn journal_fail_superblock(journal: ptr journal_s) -> void {
    unsafe {
        (*journal).j_sb_buffer = null;
    }
}
fn journal_get_superblock(journal: ptr journal_s) -> i32 {
    var bh: ptr buffer_head = null;
    var sb: ptr journal_superblock_s = null;
    var err: i32 = -100;
    unsafe {
        bh = (*journal).j_sb_buffer;
    }
    var failed: bool = false;
    var up1: i32 = buffer_uptodate(bh);
    if (up1 == 0) {
        var up2: i32 = buffer_uptodate(bh);
        if (up2 == 0) {
            var pr: i32 = printk("JBD: IO error reading journal superblock\n");
            failed = true;
        }
    }
    if (!failed) {
        err = -101;
        var bad: bool = false;
        unsafe {
            if ((*sb).s_header.h_magic != (0 as c_uint)) {
                bad = true;
            }
            if ((*sb).s_blocksize != ((*journal).j_blocksize as c_uint)) {
                bad = true;
            }
        }
        if (bad) {
            var pr2: i32 = printk("JBD: no valid journal superblock found\n");
            failed = true;
        }
    }
    if (!failed) {
        var bt: c_uint = 0;
        unsafe {
            bt = (*sb).s_header.h_blocktype;
        }
        match (bt) {
            0 => { }
            1 => { }
            default => { failed = true; }
        }
    }
    if (!failed) {
        var smax: c_uint = 0;
        var jmax: c_uint = 0;
        unsafe {
            smax = (*sb).s_maxlen;
            jmax = (*journal).j_maxlen;
        }
        if (smax < jmax) {
            unsafe {
                (*journal).j_maxlen = smax;
            }
        } else if (smax > jmax) {
            var pr3: i32 = printk("JBD: journal file too short\n");
            failed = true;
        }
    }
    if (!failed) {
        return 0;
    }
    journal_fail_superblock(journal);
    return err;
}
fn load_superblock(journal: ptr journal_s) -> i32 {
    var r: i32 = journal_get_superblock(journal);
    return 0;
}
fn jbd2_journal_update_format(journal: ptr journal_s) -> i32 {
    var r: i32 = journal_get_superblock(journal);
    return 0;
}
fn jbd2_journal_wipe(journal: ptr journal_s, write: i32) -> i32 {
    var r: i32 = load_superblock(journal);
    return 0;
}
