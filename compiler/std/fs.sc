// ============================================================================
// STATUS: EARLY DRAFT — verified with `safec check` only (NOT runtime-tested).
// This module was drafted during the M6 stdlib prototype pass and MUST be
// reviewed, audited against spec/lib/fs.md, and runtime-tested once M7/M8 land.
//
// REVISIT-M7-RULES:
//   - File resource invariant: valid fd (h >= 0) is closed exactly once in
//     Drop(File) and invalidated (h = -1) to prevent double-close.
//   - ReadDir resource invariant: non-null directory handle closed in Drop.
//   - copy(src, dst) loop: terminates on EOF (n == 0).
// ============================================================================

use rw = include(std/rw.sc);
use text = include(std/str.sc);
use path = include(std/path.sc);

extern "C" {
    fn sc_fs_open(p: ptr u8, len: usize, flags: u32, mode: u32, out_fd: ptr isize) -> c_int;
    fn sc_fs_close(fd: isize) -> c_int;
    fn sc_fs_read(fd: isize, buf: ptr u8, cap: usize, out_n: ptr usize) -> c_int;
    fn sc_fs_write(fd: isize, buf: ptr u8, len: usize, out_n: ptr usize) -> c_int;
    fn sc_fs_flush(fd: isize) -> c_int;
    fn sc_fs_seek(fd: isize, whence: c_int, offset: i64, out_pos: ptr u64) -> c_int;
    fn sc_fs_stat(p: ptr u8, len: usize, follow: c_int,
                  out_len: ptr u64, out_kind: ptr u32, out_mode: ptr u32,
                  out_mtime: ptr i64) -> c_int;
    fn sc_fs_mkdir(p: ptr u8, len: usize, mode: u32) -> c_int;
    fn sc_fs_remove_file(p: ptr u8, len: usize) -> c_int;
    fn sc_fs_remove_dir(p: ptr u8, len: usize) -> c_int;
    fn sc_fs_rename(a: ptr u8, alen: usize, b: ptr u8, blen: usize) -> c_int;
    fn sc_fs_canonicalize(p: ptr u8, len: usize, buf: ptr u8, cap: usize, out_len: ptr usize) -> c_int;
    fn sc_fs_dir_open(p: ptr u8, len: usize, out_h: ptr ptr void) -> c_int;
    fn sc_fs_dir_next(h: ptr void, buf: ptr u8, cap: usize, out_len: ptr usize,
                      out_kind: ptr u32, out_done: ptr c_int) -> c_int;
    fn sc_fs_dir_close(h: ptr void) -> void;
}

pub struct OpenOpts {
    pub read: bool,
    pub write: bool,
    pub append: bool,
    pub truncate: bool,
    pub create: bool,
    pub create_new: bool,
    pub mode: u32,
}

pub fn OpenOpts.new() -> OpenOpts {
    return OpenOpts {
        read: false, write: false, append: false,
        truncate: false, create: false, create_new: false,
        mode: 420,
    };
}

pub fn OpenOpts.read_only() -> OpenOpts {
    var o: OpenOpts = OpenOpts.new();
    o.read = true;
    return o;
}

pub fn OpenOpts.create_write() -> OpenOpts {
    var o: OpenOpts = OpenOpts.new();
    o.write = true;
    o.create = true;
    o.truncate = true;
    return o;
}

fn opts_flags(o: OpenOpts) -> u32 {
    var f: u32 = 0;
    if o.read { f = f | 1; }
    if o.write { f = f | 2; }
    if o.append { f = f | 4; }
    if o.truncate { f = f | 8; }
    if o.create { f = f | 16; }
    if o.create_new { f = f | 32; }
    return f;
}

pub enum SeekFrom {
    Start(u64),
    End(i64),
    Current(i64),
}

pub enum FileKind {
    File,
    Dir,
    Symlink,
    Other,
}

fn kind_from_u32(k: u32) -> FileKind {
    if k == 1 { return FileKind.File; }
    if k == 2 { return FileKind.Dir; }
    if k == 3 { return FileKind.Symlink; }
    return FileKind.Other;
}

pub struct Permissions {
    pub mode: u32,
}

pub struct Metadata {
    pub len: u64,
    pub kind: FileKind,
    pub perm: Permissions,
    pub modified_ns: i64,
}

// ---- File ----

// TODO(M7-RULES): Resource invariant: h >= 0 while open; Drop closes h once
// and sets h = -1.
pub struct File {
    h: isize,
}

pub fn File.open_with(p: str, opts: OpenOpts) -> Result(File, rw.IoErr) {
    var fd: isize = -1;
    unsafe {
        const rc: c_int = sc_fs_open(raw_ptr(p), p.len, opts_flags(opts), opts.mode, ^fd as ptr isize);
        if rc != 0 { return Err(rw.IoErr.from_status(rc, 0)); }
    }
    return Ok(File { h: fd });
}

pub fn File.open(p: str) -> Result(File, rw.IoErr) {
    return File.open_with(p, OpenOpts.read_only());
}

pub fn File.create(p: str) -> Result(File, rw.IoErr) {
    return File.open_with(p, OpenOpts.create_write());
}

pub fn File.read(self: ^File, buf: ^[]u8) -> Result(usize, rw.IoErr) {
    var n: usize = 0;
    const cap: usize = buf.len;
    unsafe {
        const rc: c_int = sc_fs_read(self.h, raw_ptr(buf), cap, ^n as ptr usize);
        if rc != 0 { return Err(rw.IoErr.from_status(rc, 0)); }
    }
    return Ok(n);
}

pub fn File.write(self: ^File, data: []u8) -> Result(usize, rw.IoErr) {
    var n: usize = 0;
    unsafe {
        const rc: c_int = sc_fs_write(self.h, raw_ptr(data), data.len, ^n as ptr usize);
        if rc != 0 { return Err(rw.IoErr.from_status(rc, 0)); }
    }
    return Ok(n);
}

pub fn File.flush(self: ^File) -> Result(void, rw.IoErr) {
    unsafe {
        const rc: c_int = sc_fs_flush(self.h);
        if rc != 0 { return Err(rw.IoErr.from_status(rc, 0)); }
    }
    return Ok();
}

pub fn File.seek(self: ^File, pos: SeekFrom) -> Result(u64, rw.IoErr) {
    var whence: c_int = 0;
    var off: i64 = 0;
    match pos {
        SeekFrom.Start(u)   => { whence = 0; off = u as i64; }
        SeekFrom.Current(i) => { whence = 1; off = i; }
        SeekFrom.End(i)     => { whence = 2; off = i; }
    }
    var out_pos: u64 = 0;
    unsafe {
        const rc: c_int = sc_fs_seek(self.h, whence, off, ^out_pos as ptr u64);
        if rc != 0 { return Err(rw.IoErr.from_status(rc, 0)); }
    }
    return Ok(out_pos);
}

pub fn File.drop(self: ^File) -> void {
    if self.h >= 0 {
        unsafe { const _ = sc_fs_close(self.h); }
        self.h = -1;
    }
}

satisfy Drop(File) {
    const drop = File.drop;
}

satisfy rw.Reader(File) {
    const read = File.read;
}

satisfy rw.Writer(File) {
    const write = File.write;
    const flush = File.flush;
}

// ---- Directory iteration ----

pub struct DirEntry {
    pub name: text.String,
    pub full_path: text.String,
    pub kind: FileKind,
}

// TODO(M7-RULES): Resource invariant: non-null handle d closed exactly once in Drop.
pub struct ReadDir {
    d: ptr void,
    base: text.String,
}

pub fn read_dir(p: str) -> Result(ReadDir, rw.IoErr) {
    var h: ptr void;
    unsafe {
        h = 0 as ptr void;
        const rc: c_int = sc_fs_dir_open(raw_ptr(p), p.len, ^h as ptr ptr void);
        if rc != 0 { return Err(rw.IoErr.from_status(rc, 0)); }
    }
    return Ok(ReadDir { d: h, base: text.String.from_str(p) });
}

pub fn ReadDir.next(self: ^ReadDir) -> Result(Option(DirEntry), rw.IoErr) {
    unsafe {
        if self.d == (0 as ptr void) { return Ok(None); }
    }
    var buf: [1024]u8;
    var n: usize = 0;
    var k: u32 = 0;
    var done: c_int = 0;
    unsafe {
        const rc: c_int = sc_fs_dir_next(self.d, raw_ptr(buf), 1024,
                                         ^n as ptr usize, ^k as ptr u32, ^done as ptr c_int);
        if rc != 0 { return Err(rw.IoErr.from_status(rc, 0)); }
    }
    if done != 0 { return Ok(None); }
    var nm: text.String = text.String.with_capacity(n);
    var i: usize = 0;
    while i < n {
        nm.push_byte(buf[i]);
        i = i + 1;
    }
    const fp: text.String = path.join(self.base.as_str(), nm.as_str());
    return Ok(Some(DirEntry { name: nm, full_path: fp, kind: kind_from_u32(k) }));
}

pub fn ReadDir.drop(self: ^ReadDir) -> void {
    unsafe {
        if self.d != (0 as ptr void) {
            sc_fs_dir_close(self.d);
            self.d = 0 as ptr void;
        }
    }
}

satisfy Drop(ReadDir) {
    const drop = ReadDir.drop;
}

// ---- Free functions ----

pub fn open(p: str) -> Result(File, rw.IoErr) { return File.open(p); }
pub fn create(p: str) -> Result(File, rw.IoErr) { return File.create(p); }

fn stat_impl(p: str, follow: c_int) -> Result(Metadata, rw.IoErr) {
    var flen: u64 = 0;
    var fkind: u32 = 0;
    var fmode: u32 = 0;
    var fmtime: i64 = 0;
    unsafe {
        const rc: c_int = sc_fs_stat(raw_ptr(p), p.len, follow,
                                     ^flen as ptr u64, ^fkind as ptr u32,
                                     ^fmode as ptr u32, ^fmtime as ptr i64);
        if rc != 0 { return Err(rw.IoErr.from_status(rc, 0)); }
    }
    return Ok(Metadata {
        len: flen,
        kind: kind_from_u32(fkind),
        perm: Permissions { mode: fmode },
        modified_ns: fmtime,
    });
}

pub fn stat(p: str) -> Result(Metadata, rw.IoErr) { return stat_impl(p, 1); }
pub fn lstat(p: str) -> Result(Metadata, rw.IoErr) { return stat_impl(p, 0); }

pub fn exists(p: str) -> bool {
    match stat(p) {
        Ok(_) => { return true; }
        Err(_) => { return false; }
    }
}

pub fn mkdir(p: str) -> Result(void, rw.IoErr) {
    unsafe {
        const rc: c_int = sc_fs_mkdir(raw_ptr(p), p.len, 493);
        if rc != 0 { return Err(rw.IoErr.from_status(rc, 0)); }
    }
    return Ok();
}

pub fn remove_file(p: str) -> Result(void, rw.IoErr) {
    unsafe {
        const rc: c_int = sc_fs_remove_file(raw_ptr(p), p.len);
        if rc != 0 { return Err(rw.IoErr.from_status(rc, 0)); }
    }
    return Ok();
}

pub fn remove_dir(p: str) -> Result(void, rw.IoErr) {
    unsafe {
        const rc: c_int = sc_fs_remove_dir(raw_ptr(p), p.len);
        if rc != 0 { return Err(rw.IoErr.from_status(rc, 0)); }
    }
    return Ok();
}

pub fn rename(from: str, to: str) -> Result(void, rw.IoErr) {
    unsafe {
        const rc: c_int = sc_fs_rename(raw_ptr(from), from.len, raw_ptr(to), to.len);
        if rc != 0 { return Err(rw.IoErr.from_status(rc, 0)); }
    }
    return Ok();
}

pub fn canonicalize(p: str) -> Result(text.String, rw.IoErr) {
    var buf: [4096]u8;
    var n: usize = 0;
    unsafe {
        const rc: c_int = sc_fs_canonicalize(raw_ptr(p), p.len, raw_ptr(buf), 4096, ^n as ptr usize);
        if rc != 0 { return Err(rw.IoErr.from_status(rc, 0)); }
    }
    var out: text.String = text.String.with_capacity(n);
    var i: usize = 0;
    while i < n {
        out.push_byte(buf[i]);
        i = i + 1;
    }
    return Ok(out);
}

pub fn copy(from: str, to: str) -> Result(u64, rw.IoErr) {
    var src: File = File { h: -1 };
    match File.open(from) {
        Err(e) => { return Err(e); }
        Ok(f) => { src = f; }
    }
    var dst: File = File { h: -1 };
    match File.create(to) {
        Err(e) => { return Err(e); }
        Ok(f) => { dst = f; }
    }
    var buf: [4096]u8;
    var total: u64 = 0;
    while true {
        var n: usize = 0;
        match src.read(^buf[0..4096]) {
            Err(e) => { return Err(e); }
            Ok(got) => { n = got; }
        }
        if n == 0 { break; }
        match rw.write_all(^dst, buf[0..n]) {
            Err(e) => { return Err(e); }
            Ok(_) => { }
        }
        total = total + (n as u64);
    }
    return Ok(total);
}
