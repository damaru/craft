// Runtime test for std/path.
use path = include(std/path.sc);
use text = include(std/str.sc);
use io = cinclude("stdio.h");

fn main() -> i32 {
    var ok: i32 = 1;
    if !text.equal(path.normalize("a/./b//../c/").as_str(), "a/c") { return 1; }
    if !text.equal(path.join("a/", "b").as_str(), "a/b") { return 2; }
    if !text.equal(path.dirname("/usr/lib/"), "/usr") { return 3; }
    if !text.equal(path.basename("/usr/lib/"), "lib") { return 4; }
    match path.extension("archive.tar.gz") {
        Some(x) => { if !text.equal(x, "gz") { return 5; } }
        None => { return 6; }
    }
    const p = path.Path.new("a/b/c");
    match p.parent() {
        Some(par) => { if !text.equal(par.as_str(), "a/b") { return 7; } }
        None => { return 8; }
    }
    match path.Path.new("/a/b/c").strip_prefix(path.Path.new("/a")) {
        Some(r) => { if !text.equal(r.as_str(), "b/c") { return 9; } }
        None => { return 10; }
    }
    var b: path.PathBuf = path.PathBuf.from_str("a/b");
    b.push("c");
    if !text.equal(b.as_str(), "a/b/c") { return 11; }
    if !b.set_extension("txt") { return 12; }
    if !text.equal(b.as_str(), "a/b/c.txt") { return 13; }
    if !b.pop() { return 14; }
    if !text.equal(b.as_str(), "a/b") { return 15; }
    unsafe { io.printf("path ok=%d\n", ok); }
    return 0;
}
