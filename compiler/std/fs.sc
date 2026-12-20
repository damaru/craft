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
    fn sc_fs_open(p: ptr const u8, n: usize, flags: u32, mode: u32, out_h: ptr isize) -> c_int;
    fn sc_fs_close(h: isize) -> c_int;
    fn sc_fs_read(h: isize, buf: ptr u8, n: usize, got: ptr usize, cancellable: c_int) -> c_int;
    fn sc_fs_write(h: isize, buf: ptr const u8, n: usize, sent: ptr usize, cancellable: c_int) -> c_int;
    fn sc_fs_sync(h: isize, data_only: c_int) -> c_int;
    fn sc_fs_seek(h: isize, whence: c_int, off: i64, pos: ptr u64) -> c_int;
    fn sc_fs_stat(p: ptr const u8, n: usize, follow: c_int, out: ptr ScStat) -> c_int;
    fn sc_fs_mkdir(p: ptr const u8, n: usize, mode: u32) -> c_int;
    fn sc_fs_remove_file(p: ptr const u8, n: usize) -> c_int;
    fn sc_fs_remove_dir(p: ptr const u8, n: usize) -> c_int;
    fn sc_fs_rename(a: ptr const u8, alen: usize, b: ptr const u8, blen: usize) -> c_int;
    fn sc_fs_realpath(p: ptr const u8, n: usize, buf: ptr u8, cap: usize, out_len: ptr usize) -> c_int;
    fn sc_fs_dir_open(p: ptr const u8, n: usize, d: ptr u64) -> c_int;
    fn sc_fs_dir_next(d: ptr u64, e: ptr ScDirent, done: ptr c_int) -> c_int;
    fn sc_fs_dir_close(d: ptr u64) -> void;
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
    if k == 0 { return FileKind.File; }
    if k == 1 { return FileKind.Dir; }
    if k == 2 { return FileKind.Symlink; }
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

struct ScStat {
    len: u64,
    kind: c_int,
    mode: u32,
    mtime_s: i64,
    atime_s: i64,
    ctime_s: i64,
    mtime_ns: u32,
    atime_ns: u32,
    ctime_ns: u32,
    has_m: c_int,
    has_a: c_int,
    has_c: c_int,
}

struct ScDirent {
    name: [1024]u8,
    nlen: usize,
    kind: c_int,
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
        const rc: c_int = sc_fs_read(self.h, raw_ptr(buf), cap, ^n as ptr usize, 0);
        if rc != 0 { return Err(rw.IoErr.from_status(rc, 0)); }
    }
    return Ok(n);
}

pub fn File.write(self: ^File, data: []u8) -> Result(usize, rw.IoErr) {
    var n: usize = 0;
    unsafe {
        const rc: c_int = sc_fs_write(self.h, raw_ptr(data), data.len, ^n as ptr usize, 0);
        if rc != 0 { return Err(rw.IoErr.from_status(rc, 0)); }
    }
    return Ok(n);
}

pub fn File.flush(self: ^File) -> Result(void, rw.IoErr) {
    unsafe {
        const rc: c_int = sc_fs_sync(self.h, 0);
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
    d: [8]u64,
    has_d: bool,
    base: text.String,
}

pub fn read_dir(p: str) -> Result(ReadDir, rw.IoErr) {
    var d: [8]u64;
    var i: usize = 0;
    while i < 8 { d[i] = 0; i = i + 1; }
    unsafe {
        const rc: c_int = sc_fs_dir_open(raw_ptr(p), p.len, ^d[0] as ptr u64);
        if rc != 0 { return Err(rw.IoErr.from_status(rc, 0)); }
    }
    return Ok(ReadDir { d: d, has_d: true, base: text.String.from_str(p) });
}

pub fn ReadDir.next(self: ^ReadDir) -> Result(Option(DirEntry), rw.IoErr) {
    unsafe {
        if !self.has_d { return Ok(None); }
    }
    var ent: ScDirent;
    var done: c_int = 0;
    unsafe {
        const rc: c_int = sc_fs_dir_next(^self.d[0] as ptr u64, ^ent as ptr ScDirent, ^done as ptr c_int);
        if rc != 0 { return Err(rw.IoErr.from_status(rc, 0)); }
    }
    if done != 0 { return Ok(None); }
    var n: usize = ent.nlen;
    var k: u32 = ent.kind as u32;
    var nm: text.String = text.String.with_capacity(n);
    var i: usize = 0;
    while i < n {
        nm.push_byte(ent.name[i]);
        i = i + 1;
    }
    const fp: text.String = path.join(self.base.as_str(), nm.as_str());
    return Ok(Some(DirEntry { name: nm, full_path: fp, kind: kind_from_u32(k) }));
}

pub fn ReadDir.drop(self: ^ReadDir) -> void {
    unsafe {
        if self.has_d {
            sc_fs_dir_close(^self.d[0] as ptr u64);
            self.has_d = false;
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
    var st: ScStat;
    unsafe {
        const rc: c_int = sc_fs_stat(raw_ptr(p), p.len, follow, ^st as ptr ScStat);
        if rc != 0 { return Err(rw.IoErr.from_status(rc, 0)); }
    }
    flen = st.len;
    fkind = st.kind as u32;
    fmode = st.mode;
    fmtime = st.mtime_s * 1000000000 + (st.mtime_ns as i64);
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
        const rc: c_int = sc_fs_realpath(raw_ptr(p), p.len, raw_ptr(buf), 4096, ^n as ptr usize);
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
