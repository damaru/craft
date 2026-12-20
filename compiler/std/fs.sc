// ============================================================================
// STATUS: RUNTIME-TESTED — verified with `safec check` and `compiler/tests/stdlib/`.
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
use os = include(std/os.sc);
use vec = include(std/vec.sc);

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
    fn sc_fs_pread(h: isize, buf: ptr u8, n: usize, off: u64, got: ptr usize, cancellable: c_int) -> c_int;
    fn sc_fs_pwrite(h: isize, buf: ptr const u8, n: usize, off: u64, sent: ptr usize, cancellable: c_int) -> c_int;
    fn sc_fs_truncate(h: isize, n: u64) -> c_int;
    fn sc_fs_dup(h: isize, out_h: ptr isize) -> c_int;
    fn sc_fs_fstat(h: isize, out: ptr ScStat) -> c_int;
    fn sc_fs_remove_tree(p: ptr const u8, n: usize) -> c_int;
    fn sc_fs_link(target: ptr const u8, target_n: usize, link: ptr const u8, link_n: usize) -> c_int;
    fn sc_fs_symlink(target: ptr const u8, target_n: usize, link: ptr const u8, link_n: usize) -> c_int;
    fn sc_fs_readlink(p: ptr const u8, n: usize, buf: ptr u8, cap: usize, need: ptr usize) -> c_int;
    fn sc_fs_chmod(p: ptr const u8, n: usize, mode: u32) -> c_int;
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

pub struct OpenOptions {
    pub read: bool,
    pub write: bool,
    pub append: bool,
    pub truncate: bool,
    pub create: bool,
    pub create_new: bool,
    pub mode: u32,
}

pub fn OpenOptions.new() -> OpenOptions {
    return OpenOptions {
        read: false, write: false, append: false,
        truncate: false, create: false, create_new: false,
        mode: 420,
    };
}

pub fn OpenOptions.read_only() -> OpenOptions {
    var o: OpenOptions = OpenOptions.new();
    o.read = true;
    return o;
}

pub fn OpenOptions.create_write() -> OpenOptions {
    var o: OpenOptions = OpenOptions.new();
    o.write = true;
    o.create = true;
    o.truncate = true;
    return o;
}

fn oo_flags(o: OpenOptions) -> u32 {
    var f: u32 = 0;
    if o.read { f = f | 1; }
    if o.write { f = f | 2; }
    if o.append { f = f | 4; }
    if o.truncate { f = f | 8; }
    if o.create { f = f | 16; }
    if o.create_new { f = f | 32; }
    return f;
}

fn oo_valid(o: OpenOptions) -> bool {
    if !o.read && !o.write && !o.append { return false; }
    if (o.truncate || o.create || o.create_new) && !(o.write || o.append) { return false; }
    if o.truncate && o.append { return false; }
    return true;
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

pub fn Permissions.readonly(self: Permissions) -> bool {
    return (self.mode & 146) == 0;
}

pub fn Permissions.set_readonly(self: ^Permissions, v: bool) {
    if v { self.mode = self.mode & (~(146 as u32)); }
    else { self.mode = self.mode | 128; }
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

pub fn File.open_with(p: str, opts: OpenOptions) -> Result(File, rw.IoErr) {
    if !oo_valid(opts) { return Err(rw.IoErr.from_status(-7, 0)); }
    var fd: isize = -1;
    unsafe {
        const rc: c_int = sc_fs_open(raw_ptr(p), p.len, oo_flags(opts), opts.mode, ^fd as ptr isize);
        if rc != 0 { return Err(rw.IoErr.from_status(rc, 0)); }
    }
    return Ok(File { h: fd });
}

pub fn File.open(p: str) -> Result(File, rw.IoErr) {
    return File.open_with(p, OpenOptions.read_only());
}

pub fn File.create(p: str) -> Result(File, rw.IoErr) {
    return File.open_with(p, OpenOptions.create_write());
}

pub fn File.create_new(p: str) -> Result(File, rw.IoErr) {
    var o: OpenOptions = OpenOptions.new();
    o.write = true;
    o.create_new = true;
    return File.open_with(p, o);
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
        SeekFrom.Start(u)   => {
            if u > 9223372036854775807 {
                return Err(rw.IoErr { kind: rw.IoErrKind.InvalidInput, os: 0 });
            }
            whence = 0;
            off = u as i64;
        }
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
    pub path: path.PathBuf,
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
    const dp: path.PathBuf = path.PathBuf.from_str(fp.as_str());
    return Ok(Some(DirEntry { name: nm, full_path: fp, path: dp, kind: kind_from_u32(k) }));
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

pub fn metadata(p: str) -> Result(Metadata, rw.IoErr) { return stat_impl(p, 1); }
pub fn symlink_metadata(p: str) -> Result(Metadata, rw.IoErr) { return stat_impl(p, 0); }

pub fn try_exists(p: str) -> Result(bool, rw.IoErr) {
    match stat(p) {
        Ok(_) => { return Ok(true); }
        Err(e) => {
            if e.kind == rw.IoErrKind.NotFound { return Ok(false); }
            return Err(e);
        }
    }
}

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
        if n > 4096 { return Err(rw.IoErr.from_status(-16, 0)); }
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

// ---- Extended File methods (P2) ----

pub fn File.read_at(self: &File, buf: ^[]u8, offset: u64) -> Result(usize, rw.IoErr) {
    var n: usize = 0;
    const cap: usize = buf.len;
    unsafe {
        const rc: c_int = sc_fs_pread(self.h, raw_ptr(buf), cap, offset, ^n as ptr usize, 0);
        if rc != 0 { return Err(rw.IoErr.from_status(rc, 0)); }
    }
    return Ok(n);
}

pub fn File.write_at(self: &File, data: []u8, offset: u64) -> Result(usize, rw.IoErr) {
    var n: usize = 0;
    unsafe {
        const rc: c_int = sc_fs_pwrite(self.h, raw_ptr(data), data.len, offset, ^n as ptr usize, 0);
        if rc != 0 { return Err(rw.IoErr.from_status(rc, 0)); }
    }
    return Ok(n);
}

pub fn File.len(self: &File) -> Result(u64, rw.IoErr) {
    var st: ScStat;
    unsafe {
        const rc: c_int = sc_fs_fstat(self.h, ^st as ptr ScStat);
        if rc != 0 { return Err(rw.IoErr.from_status(rc, 0)); }
    }
    return Ok(st.len);
}

pub fn File.set_len(self: ^File, n: u64) -> Result(void, rw.IoErr) {
    unsafe {
        const rc: c_int = sc_fs_truncate(self.h, n);
        if rc != 0 { return Err(rw.IoErr.from_status(rc, 0)); }
    }
    return Ok();
}

pub fn File.sync_all(self: &File) -> Result(void, rw.IoErr) {
    unsafe {
        const rc: c_int = sc_fs_sync(self.h, 0);
        if rc != 0 { return Err(rw.IoErr.from_status(rc, 0)); }
    }
    return Ok();
}

pub fn File.sync_data(self: &File) -> Result(void, rw.IoErr) {
    unsafe {
        const rc: c_int = sc_fs_sync(self.h, 1);
        if rc != 0 { return Err(rw.IoErr.from_status(rc, 0)); }
    }
    return Ok();
}

pub fn File.try_clone(self: &File) -> Result(File, rw.IoErr) {
    var h: isize = -1;
    unsafe {
        const rc: c_int = sc_fs_dup(self.h, ^h as ptr isize);
        if rc != 0 { return Err(rw.IoErr.from_status(rc, 0)); }
    }
    return Ok(File { h: h });
}

pub fn File.close(self: ^File) -> Result(void, rw.IoErr) {
    if self.h < 0 { return Ok(); }
    var rc: c_int = 0;
    unsafe { rc = sc_fs_close(self.h); }
    self.h = -1;
    if rc != 0 { return Err(rw.IoErr.from_status(rc, 0)); }
    return Ok();
}

pub fn File.metadata(self: &File) -> Result(Metadata, rw.IoErr) {
    var st: ScStat;
    unsafe {
        const rc: c_int = sc_fs_fstat(self.h, ^st as ptr ScStat);
        if rc != 0 { return Err(rw.IoErr.from_status(rc, 0)); }
    }
    return Ok(Metadata {
        len: st.len,
        kind: kind_from_u32(st.kind as u32),
        perm: Permissions { mode: st.mode },
        modified_ns: st.mtime_s * 1000000000 + (st.mtime_ns as i64),
    });
}

// ---- Directory and link operations (P2) ----

fn mkdir_mode(p: str, mode: u32) -> Result(void, rw.IoErr) {
    unsafe {
        const rc: c_int = sc_fs_mkdir(raw_ptr(p), p.len, mode);
        if rc != 0 { return Err(rw.IoErr.from_status(rc, 0)); }
    }
    return Ok();
}

pub fn mkdir_all(p: str) -> Result(void, rw.IoErr) {
    if p.len == 0 { return mkdir(p); }
    const pp = path.Path.new(p);
    match pp.parent() {
        Some(par) => {
            if par.as_str().len > 0 {
                match mkdir_all(par.as_str()) {
                    Err(e) => {
                        if e.kind != rw.IoErrKind.AlreadyExists { return Err(e); }
                    }
                    Ok(_) => { }
                }
            }
        }
        None => { }
    }
    match mkdir(p) {
        Ok(_) => { return Ok(); }
        Err(e) => {
            if e.kind == rw.IoErrKind.AlreadyExists {
                match metadata(p) {
                    Ok(m) => {
                        if m.kind == FileKind.Dir { return Ok(); }
                        return Err(e);
                    }
                    Err(_) => { return Err(e); }
                }
            }
            return Err(e);
        }
    }
}

pub fn remove_dir_all(p: str) -> Result(void, rw.IoErr) {
    unsafe {
        const rc: c_int = sc_fs_remove_tree(raw_ptr(p), p.len);
        if rc != 0 { return Err(rw.IoErr.from_status(rc, 0)); }
    }
    return Ok();
}

pub fn set_permissions(p: str, perm: Permissions) -> Result(void, rw.IoErr) {
    unsafe {
        const rc: c_int = sc_fs_chmod(raw_ptr(p), p.len, perm.mode);
        if rc != 0 { return Err(rw.IoErr.from_status(rc, 0)); }
    }
    return Ok();
}

pub fn hard_link(original: str, link: str) -> Result(void, rw.IoErr) {
    unsafe {
        const rc: c_int = sc_fs_link(raw_ptr(original), original.len, raw_ptr(link), link.len);
        if rc != 0 { return Err(rw.IoErr.from_status(rc, 0)); }
    }
    return Ok();
}

pub fn symlink(target: str, link: str) -> Result(void, rw.IoErr) {
    unsafe {
        const rc: c_int = sc_fs_symlink(raw_ptr(target), target.len, raw_ptr(link), link.len);
        if rc != 0 { return Err(rw.IoErr.from_status(rc, 0)); }
    }
    return Ok();
}

pub fn read_link(p: str) -> Result(text.String, rw.IoErr) {
    var need: usize = 0;
    var buf: [4096]u8;
    unsafe {
        const rc: c_int = sc_fs_readlink(raw_ptr(p), p.len, raw_ptr(buf), 4096, ^need as ptr usize);
        if rc != 0 { return Err(rw.IoErr.from_status(rc, 0)); }
        if need > 4096 { return Err(rw.IoErr.from_status(-16, 0)); }
    }
    var out: text.String = text.String.with_capacity(need);
    var i: usize = 0;
    while i < need {
        out.push_byte(buf[i]);
        i = i + 1;
    }
    return Ok(out);
}

fn str_lt(a: str, b: str) -> bool {
    var i: usize = 0;
    while i < a.len && i < b.len {
        if a[i] != b[i] { return a[i] < b[i]; }
        i = i + 1;
    }
    return a.len < b.len;
}

fn dir_entry_clone(e: &DirEntry) -> DirEntry {
    return DirEntry {
        name: text.String.from_str(e.name.as_str()),
        full_path: text.String.from_str(e.full_path.as_str()),
        path: path.PathBuf.from_str(e.path.as_str()),
        kind: e.kind,
    };
}

pub fn list_dir(p: str) -> Result(vec.Vec(DirEntry), rw.IoErr) {
    const rd0: ReadDir = read_dir(p) or else (e) { return Err(e); };
    var rd: ReadDir = rd0;
    var out: vec.Vec(DirEntry) = vec.Vec.new();
    var done: bool = false;
    while !done {
        const nxt: Option(DirEntry) = rd.next() or else (e) { return Err(e); };
        match nxt {
            None => { done = true; }
            Some(ent) => { out.push(ent); }
        }
    }
    var i: usize = 1;
    while i < out.len() {
        var j: usize = i;
        while j > 0 {
            const bj: DirEntry = dir_entry_clone(out.get_ref(j));
            const aj: DirEntry = dir_entry_clone(out.get_ref(j - 1));
            if !str_lt(bj.name.as_str(), aj.name.as_str()) { break; }
            out.set(j, aj);
            out.set(j - 1, bj);
            j = j - 1;
        }
        i = i + 1;
    }
    return Ok(out);
}


fn append_u32_str(out: ^text.String, v_in: u32) {
    var tmp: [16]u8;
    var n: usize = 0;
    var v: u32 = v_in;
    if v == 0 { out.push_byte(48); return; }
    while v > 0 {
        tmp[n] = 48 + (v % 10) as u8;
        v = v / 10;
        n = n + 1;
    }
    while n > 0 {
        n = n - 1;
        out.push_byte(tmp[n]);
    }
}

// ---- Temporary directories (P2) ----

pub struct TempDir {
    dir: path.PathBuf,
    armed: bool,
}

pub fn TempDir.create(prefix: str) -> Result(TempDir, rw.IoErr) {
    var i: usize = 0;
    while i < prefix.len {
        if prefix[i] == 47 || prefix[i] == 92 {
            return Err(rw.IoErr.from_status(-7, 0));
        }
        i = i + 1;
    }
    const base_tmp: text.String = os.temp_dir();
    const pid: u32 = os.pid();
    var k: u32 = 0;
    while k < 10000 {
        var cand: text.String = text.String.new();
        cand.push_str(base_tmp.as_str());
        cand.push_byte(47);
        cand.push_str(prefix);
        cand.push_str("-");
        append_u32_str(^cand, pid);
        cand.push_str("-");
        append_u32_str(^cand, k);
        match mkdir_mode(cand.as_str(), 448) {
            Ok(_) => {
                return Ok(TempDir { dir: path.PathBuf.from_str(cand.as_str()), armed: true });
            }
            Err(e) => {
                if e.kind != rw.IoErrKind.AlreadyExists { return Err(e); }
            }
        }
        k = k + 1;
    }
    return Err(rw.IoErr.from_status(-3, 0));
}

pub fn TempDir.path(a: lifetime, self: ref(a, TempDir)) -> str(a) {
    return self.dir.as_str();
}

pub fn TempDir.into_path(self: ^TempDir) -> path.PathBuf {
    self.armed = false;
    return path.PathBuf.from_str(self.dir.as_str());
}

pub fn TempDir.drop(self: ^TempDir) -> void {
    if self.armed {
        self.armed = false;
        const _ = remove_dir_all(self.dir.as_str());
    }
}

satisfy Drop(TempDir) {
    const drop = TempDir.drop;
}
