// Runtime test for std/fs P2 API surface.
use fs = include(std/fs.sc);
use path = include(std/path.sc);
use text = include(std/str.sc);
use rw = include(std/rw.sc);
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
    var buf: [5]u8;
    match f.read_at(^buf[0..5], 0) { Ok(n) => { if n != 5 || buf[0] != 104 { return 9; } } Err(_) => { return 10; } }
    f.sync_all() or else (e) { const _ = e; return 11; };
    f.close() or else (e) { const _ = e; return 12; };
    match fs.metadata(fp.as_str()) { Ok(m) => { if m.len != 5 { return 13; } } Err(_) => { return 14; } }
    match fs.try_exists(fp.as_str()) { Ok(y) => { if !y { return 15; } } Err(_) => { return 16; } }
    match fs.try_exists(path.join(root, "missing").as_str()) { Ok(y) => { if y { return 17; } } Err(_) => { return 18; } }
    fs.set_permissions(fp.as_str(), fs.Permissions { mode: 420 }) or else (e) { const _ = e; return 19; };
    const lp: text.String = path.join(root, "link.txt");
    fs.hard_link(fp.as_str(), lp.as_str()) or else (e) { const _ = e; return 20; };
    const sp: text.String = path.join(root, "sym.txt");
    fs.symlink(fp.as_str(), sp.as_str()) or else (e) { const _ = e; return 21; };
    match fs.read_link(sp.as_str()) {
        Ok(target) => { if !text.equal(target.as_str(), fp.as_str()) { return 22; } }
        Err(_) => { return 23; }
    };
    match fs.list_dir(root) {
        Ok(entries) => { if entries.len() < 2 { return 24; } }
        Err(_) => { return 25; }
    };
    fs.remove_dir_all(root) or else (e) { const _ = e; return 26; };
    unsafe { io.printf("fs ok\n"); }
    return 0;
}
