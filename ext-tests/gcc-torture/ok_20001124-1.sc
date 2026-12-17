// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20001124-1.c
// tags: portable c89 needs-libc
// c-note: struct super_block is defined before inode (C used an implicit
// c-note: forward pointer type). struct file is renamed file_s because file
// c-note: is a prelude name. Pointer field accesses, global s/i/f and
// c-note: pointer arithmetic are inside unsafe. Mixed long long/int expressions
// c-note: use explicit as casts; unused argc/argv params kept on main.
// c-note: isofs_bread gets an unreachable return null after exit(0).
struct super_block {
    s_blocksize: i32,
    s_blocksize_bits: c_uchar,
    s_hs: i32,
}
struct inode {
    i_size: c_longlong,
    i_sb: ptr super_block,
}
struct file_s {
    f_pos: c_longlong,
}
var s: super_block = super_block { s_blocksize: 0, s_blocksize_bits: 0, s_hs: 0 };
var i: inode = inode { i_size: 0, i_sb: null };
var f: file_s = file_s { f_pos: 0 };
extern "C" {
    fn abort() -> void;
    fn exit(code: i32) -> void;
}
fn isofs_bread(block: c_uint) -> ptr c_char {
    if (block != 0) {
        abort();
    }
    exit(0);
    return null;
}
fn do_isofs_readdir(inode: ptr inode, filp: ptr file_s) -> i32 {
    var bufsize: i32 = 0;
    var bufbits: c_uchar = 0;
    var block: c_uint = 0;
    var offset: c_uint = 0;
    var bh: ptr c_char = null;
    var hs: i32 = 0;
    var sb: ptr super_block = null;
    unsafe {
        sb = (*inode).i_sb;
        var bufsize0: i32 = (*sb).s_blocksize;
        bufsize = bufsize0;
        bufbits = (*sb).s_blocksize_bits;
        if ((*filp).f_pos >= (*inode).i_size) {
            return 0;
        }
        offset = (((*filp).f_pos) & ((bufsize - 1) as c_longlong)) as c_uint;
        block = (((*filp).f_pos) >> (bufbits as c_longlong)) as c_uint;
        hs = (*sb).s_hs;
        while ((*filp).f_pos < (*inode).i_size) {
            if (bh == null) {
                bh = isofs_bread(block);
            }
            hs += ((block << (bufbits as c_uint)) as i32);
            if (hs == 0) {
                (*filp).f_pos += 1;
            }
            if (offset >= (bufsize as c_uint)) {
                offset &= ((bufsize - 1) as c_uint);
            }
            if (*bh != 0) {
                (*filp).f_pos += 1;
            }
            (*filp).f_pos += 1;
        }
    }
    return 0;
}
fn main(argc: i32, argv: ptr ptr c_char) -> i32 {
    unsafe {
        var _u: i32 = argc;
        var _a: ptr ptr c_char = argv;
        s.s_blocksize = 512;
        s.s_blocksize_bits = 9;
        i.i_size = 2048;
        i.i_sb = (&s) as ptr super_block;
        f.f_pos = 0;
        do_isofs_readdir((&i) as ptr inode, (&f) as ptr file_s);
    }
    abort();
    return 0;
}
