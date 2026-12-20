// Runtime test for std/os P2 queries.
use os = include(std/os.sc);
use text = include(std/str.sc);
use io = cinclude("stdio.h");

fn main() -> i32 {
    if os.pid() == 0 { return 1; }
    const cw: text.String = os.cwd() or else (e) { const _ = e; return 2; };
    if cw.len() == 0 { return 3; }
    os.set_cwd(cw.as_str()) or else (e) { const _ = e; return 4; };
    const cw2: text.String = os.cwd() or else (e) { const _ = e; return 5; };
    if !text.equal(cw.as_str(), cw2.as_str()) { return 6; }
    const td: text.String = os.temp_dir();
    if td.len() == 0 { return 7; }
    const ep: text.String = os.exe_path() or else (e) { const _ = e; return 8; };
    if ep.len() == 0 { return 9; }
    const hn: text.String = os.hostname() or else (e) { const _ = e; return 10; };
    if hn.len() == 0 { return 11; }
    match os.home_dir() {
        Some(h) => { if h.len() == 0 { return 12; } }
        None => { }
    }
    unsafe { io.printf("os ok\n"); }
    return 0;
}
