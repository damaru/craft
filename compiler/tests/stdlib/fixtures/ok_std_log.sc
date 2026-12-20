// Runtime test for std/log P2 API surface.
use log = include(std/log.sc);
use text = include(std/str.sc);
use time = include(std/time.sc);
use io = cinclude("stdio.h");

fn main() -> i32 {
    if !text.equal(log.Level.name(log.Level.Warn), "warn") { return 1; }
    match log.Level.parse("WARNING") {
        Some(l) => { if log.Level.name(l) != "warn" { return 2; } }
        None => { return 3; }
    }
    match log.Level.parse("bogus") {
        Some(_) => { return 4; }
        None => { }
    }
    const f: log.Filter = log.Filter.parse("warn,net=debug,net.http=off") or else (e) { const _ = e; return 5; };
    if f.allows("net", log.Level.Warn) != true { return 6; }
    if f.allows("other", log.Level.Info) != false { return 7; }
    if f.allows("other", log.Level.Error) != true { return 8; }
    match f.max_level() {
        Some(l) => { if log.Level.name(l) != "debug" { return 9; } }
        None => { return 10; }
    }
    const fields: [2]log.Field(_) = [log.kv_str("peer", "10.0.0.1"), log.kv_u64("fd", 7)];
    const rec: log.Record(_) = log.Record {
        level: log.Level.Error,
        target: "net.http",
        msg: "accepted",
        fields: fields[0..2],
        time: time.SystemTime { secs: 0, nanos: 0 },
        file: Some("x.sc"),
        line: 12,
    };
    var t: text.String = text.String.new();
    log.format_text(&rec, ^t);
    if t.len() == 0 { return 11; }
    var j: text.String = text.String.new();
    log.format_json(&rec, ^j);
    if j.len() == 0 { return 12; }
    unsafe { io.printf("log ok\n"); }
    return 0;
}
