use arena = include(std/arena.sc);
use slice = include(std/slice.sc);
use map = include(std/map.sc);
use rc = include(std/rc.sc);
use cell = include(std/cell.sc);
use atomic = include(std/atomic.sc);
use fs = include(std/fs.sc);
use time = include(std/time.sc);
use log = include(std/log.sc);
use text = include(std/str.sc);
use path = include(std/path.sc);
use math = include(std/math.sc);
use hash = include(std/hash.sc);
use mem = include(std/mem.sc);
use fmt = include(std/fmt.sc);

fn test_arena_slice() -> i32 {
    var a = arena.Arena.new(4096);
    const s = a.alloc_slice(u32, 4);
    if s.len != 4 { return 1; }
    s[0] = 10;
    s[3] = 40;
    if s[0] != 10 || s[3] != 40 { return 2; }
    return 0;
}

fn test_slice_chunks_mut() -> i32 {
    var arr: [5]u32 = [1, 2, 3, 4, 5];
    var it = slice.chunks_mut(^arr[0..5], 2);
    match it.next() {
        Some(c1) => { if c1.len != 2 || c1[0] != 1 || c1[1] != 2 { return 10; } }
        None => { return 11; }
    }
    match it.next() {
        Some(c2) => { if c2.len != 2 || c2[0] != 3 || c2[1] != 4 { return 12; } }
        None => { return 13; }
    }
    match it.next() {
        Some(c3) => { if c3.len != 1 || c3[0] != 5 { return 14; } }
        None => { return 15; }
    }
    match it.next() {
        None => { }
        Some(_) => { return 16; }
    }
    return 0;
}

fn test_map_rehash_and_tombstones() -> i32 {
    var m: map.Map(i32, i32) = map.Map.new();
    var i: i32 = 0;
    while i < 32 {
        const prev = m.insert(i, i * 10);
        match prev {
            None => { }
            Some(_) => { return 20; }
        }
        i = i + 1;
    }
    if m.len() != 32 { return 21; }
    // Delete odd keys, then re-insert existing even keys to test tombstone probing.
    i = 1;
    while i < 32 {
        if !m.remove(&i) { return 22; }
        i = i + 2;
    }
    if m.len() != 16 { return 23; }
    i = 0;
    while i < 32 {
        const prev = m.insert(i, i * 100);
        match prev {
            Some(old) => { if old != i * 10 { return 24; } }
            None => { return 25; }
        }
        i = i + 2;
    }
    if m.len() != 16 { return 26; }
    return 0;
}

fn test_rc_cell_atomic() -> i32 {
    const r1 = rc.Rc.new(42 as i32);
    const r2 = r1.clone();
    if r1.strong_count() != 2 { return 30; }
    if *r2.get() != 42 { return 31; }

    const c = cell.RefCell.new(7 as i32);
    {
        const g1 = c.borrow();
        const g2 = c.borrow();
        if *g1 != 7 || *g2 != 7 { return 32; }
    }
    {
        var gm = c.borrow_mut();
        *gm = 99;
    }
    if *c.borrow() != 99 { return 33; }

    const at = atomic.Atomic.new(5 as u32);
    if at.load(atomic.Ordering.Acquire) != 5 { return 34; }
    at.store(12 as u32, atomic.Ordering.Release);
    match at.cas(12 as u32, 20 as u32, atomic.Ordering.AcqRel, atomic.Ordering.Acquire) {
        Ok(prev) => { if prev != 12 { return 35; } }
        Err(_) => { return 35; }
    }
    if at.load(atomic.Ordering.SeqCst) != 20 { return 36; }
    return 0;
}

fn test_fs_time_path_str_math_hash_log() -> i32 {
    // fs.Permissions.set_readonly
    var perm = fs.Permissions { mode: 493 }; // 0o755
    perm.set_readonly(true);
    if !perm.readonly() { return 40; }
    if (perm.mode & 73) != 73 { return 41; } // execute bits preserved
    perm.set_readonly(false);
    if perm.readonly() { return 42; }

    // time: Duration checked_mul / checked_div / checked_add overflow / DateTime
    const d1 = time.Duration.from_millis(1500);
    match d1.checked_mul(3) {
        Some(dm) => { if dm.secs != 4 || dm.nanos != 500000000 { return 43; } }
        None => { return 44; }
    }
    const d2 = time.Duration.from_secs(1);
    match d2.checked_div(2) {
        Some(dd) => { if dd.secs != 0 || dd.nanos != 500000000 { return 45; } }
        None => { return 46; }
    }
    const dt = time.DateTime {
        year: 1970, month: 1, day: 1,
        hour: 0, minute: 0, second: 0, nanos: 0, offset_min: 0
    };
    if dt.weekday() != 4 || dt.day_of_year() != 1 { return 47; }
    match dt.to_system_time() {
        Ok(st) => { if st.unix_secs() != 0 { return 48; } }
        Err(_) => { return 49; }
    }

    // str.is_ascii_punct & from_utf8_lossy
    if text.is_ascii_punct(0) || text.is_ascii_punct(127) { return 50; }
    if !text.is_ascii_punct(33) { return 51; } // '!'
    var bad: [3]u8 = [65, 255, 66];
    const lossy = text.String.from_utf8_lossy(bad[0..3]);
    if lossy.len() != 5 { return 52; } // 'A' + 3-byte U+FFFD + 'B'

    // path.set_file_name & set_extension
    var pb = path.PathBuf.from_str("/foo");
    pb.set_file_name("bar");
    if pb.as_str() != "/bar" { return 53; }
    var pb2 = path.PathBuf.from_str("foo.txt/");
    if !pb2.set_extension("rs") || pb2.as_str() != "foo.rs" { return 54; }

    // math.F32_MIN_POSITIVE & powif
    if !math.is_normalf(math.F32_MIN_POSITIVE) { return 55; }
    if math.powif(-1.0 as f32, 16777217) != (-1.0 as f32) { return 56; }

    // hash: prefix-free str
    var h1 = hash.SipHash24.new(1, 2);
    const s1a: str = "ab";
    const s1b: str = "c";
    s1a.hash(^h1);
    s1b.hash(^h1);
    var h2 = hash.SipHash24.new(1, 2);
    const s2a: str = "a";
    const s2b: str = "bc";
    s2a.hash(^h2);
    s2b.hash(^h2);
    if h1.finish() == h2.finish() { return 57; }

    // log.format_json valid JSON (no duplicate key, real newline)
    var flds: [1]log.Field(static) = [log.Field { key: "k", val: log.Value.Str("v") }];
    const rec = log.Record {
        time: time.SystemTime { secs: 1, nanos: 5 },
        level: log.Level.Info,
        target: "app",
        msg: "hi",
        fields: flds[0..1],
        file: None,
        line: 0,
    };
    var jout = text.String.new();
    log.format_json(&rec, ^jout);
    const js = jout.as_str();
    if js != "{\"ts\":\"1.000000005\",\"level\":\"info\",\"target\":\"app\",\"msg\":\"hi\",\"fields\":{\"k\":\"v\"}}\n" {
        return 58;
    }

    // mem.copy exact length
    var dst: [3]u8 = [0, 0, 0];
    var src: [3]u8 = [4, 5, 6];
    mem.copy(^dst[0..3], src[0..3]);
    if dst[0] != 4 || dst[2] != 6 { return 59; }

    // fmt_f64 & fmt_char
    const fv: f64 = 1.5;
    const fs_s = text.String.format(&fv);
    if fs_s.as_str() != "1.500000" { return 60; }

    return 0;
}

fn main() -> i32 {
    var rc0: i32 = test_arena_slice();
    if rc0 != 0 { return rc0; }
    rc0 = test_slice_chunks_mut();
    if rc0 != 0 { return rc0; }
    rc0 = test_map_rehash_and_tombstones();
    if rc0 != 0 { return rc0; }
    rc0 = test_rc_cell_atomic();
    if rc0 != 0 { return rc0; }
    rc0 = test_fs_time_path_str_math_hash_log();
    if rc0 != 0 { return rc0; }
    return 0;
}
