// Runtime test for std/fs P2 API surface: temp directory, file I/O,
// copy via rw.write_all, metadata, permissions, links, and list_dir.
use fs = include(std/fs.sc);
use path = include(std/path.sc);
use text = include(std/str.sc);
use io = cinclude("stdio.h");

fn main() -> i32 {
    var td: fs.TempDir = fs.TempDir.create("safec_fs_test") or else (e) { const _ = e; return 1; };
    const root: str = td.path();
    fs.mkdir_all(path.join(root, "sub").as_str()) or else (e) { const _ = e; return 2; };
    const fp: text.String = path.join(root, "sub/file.txt");
    var f: fs.File = fs.File.create(fp.as_str()) or else (e) { const _ = e; return 3; };
    var data: [5]u8 = [104, 101, 108, 108, 111];
    match f.write(data[0..5]) { Ok(n) => { if n != 5 { return 4; } } Err(_) => { return 5; } }
    f.flush() or else (e) { const _ = e; return 6; };
    match f.len() { Ok(n) => { if n != 5 { return 7; } } Err(_) => { return 8; } }
    f.sync_all() or else (e) { const _ = e; return 9; };
    f.close() or else (e) { const _ = e; return 10; };

    // A separate readable handle exercises read and read_at on the same file.
    var rd: fs.File = fs.File.open(fp.as_str()) or else (e) { const _ = e; return 11; };
    var rbuf: [5]u8;
    match rd.read(^rbuf[0..5]) { Ok(n) => { if n != 5 || rbuf[0] != 104 || rbuf[4] != 111 { return 12; } } Err(_) => { return 13; } }
    var rbuf2: [5]u8;
    match rd.read_at(^rbuf2[0..5], 0) { Ok(n) => { if n != 5 || rbuf2[1] != 101 { return 14; } } Err(_) => { return 15; } }
    rd.close() or else (e) { const _ = e; return 16; };

    // fs.copy uses the generic rw.write_all helper across the File Writer.
    const cp: text.String = path.join(root, "sub/copy.txt");
    match fs.copy(fp.as_str(), cp.as_str()) { Ok(n) => { if n != 5 { return 17; } } Err(_) => { return 18; } }
    match fs.metadata(cp.as_str()) { Ok(m) => { if m.len != 5 { return 19; } } Err(_) => { return 20; } }
    match fs.try_exists(fp.as_str()) { Ok(y) => { if !y { return 21; } } Err(_) => { return 22; } }
    match fs.try_exists(path.join(root, "missing").as_str()) { Ok(y) => { if y { return 23; } } Err(_) => { return 24; } }
    fs.set_permissions(cp.as_str(), fs.Permissions { mode: 420 }) or else (e) { const _ = e; return 25; };
    const lp: text.String = path.join(root, "link.txt");
    fs.hard_link(fp.as_str(), lp.as_str()) or else (e) { const _ = e; return 26; };
    const sp: text.String = path.join(root, "sym.txt");
    fs.symlink(fp.as_str(), sp.as_str()) or else (e) { const _ = e; return 27; };
    match fs.read_link(sp.as_str()) {
        Ok(target) => { if !text.equal(target.as_str(), fp.as_str()) { return 28; } }
        Err(_) => { return 29; }
    };
    var n_entries: usize = 0;
    match fs.list_dir(root) {
        Ok(entries) => { n_entries = entries.len(); if n_entries < 3 { return 30; } }
        Err(_) => { return 31; }
    };
    fs.remove_dir_all(root) or else (e) { const _ = e; return 32; };
    unsafe { io.printf("fs ok 5 %zu\n", n_entries); }
    return 0;
}
