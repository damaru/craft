// Runtime checks for APIs added in the spec-review and review-blocker pass.
use atomic = include(std/atomic.sc);
use fmt = include(std/fmt.sc);
use hash = include(std/hash.sc);
use io = include(std/io.sc);
use map = include(std/map.sc);
use os = include(std/os.sc);
use process = include(std/process.sc);
use rc = include(std/rc.sc);
use rw = include(std/rw.sc);
use sync = include(std/sync.sc);
use text = include(std/str.sc);
use time = include(std/time.sc);
use vec = include(std/vec.sc);

struct P {
    v: i32,
}

pragma(no_copy)
struct NC {
    v: i32,
}

fn P.fmt(a: lifetime, self: &P, f: ^fmt.Formatter(a)) -> Result(void, fmt.FmtErr) {
    return f.put(&self.v);
}

satisfy fmt.Format(P) {
    const fmt = P.fmt;
}

fn quiet_handler(sig: c_int) -> void {
    const _ = sig;
}

fn compile_only_from_raw(pid: u32) -> void {
    const c = unsafe { process.Child.from_raw(pid) };
    drop(c);
}

fn main() -> i32 {
    // Atomic: fetch_min/fetch_max/fetch_not.
    var av = atomic.Atomic(i32).new(5);
    if av.fetch_min(3, atomic.Ordering.SeqCst) != 5 { return 1; }
    if av.load(atomic.Ordering.SeqCst) != 3 { return 2; }
    if av.fetch_max(9, atomic.Ordering.AcqRel) != 3 { return 3; }
    if av.load(atomic.Ordering.Acquire) != 9 { return 4; }
    var ab = atomic.Atomic(bool).new(false);
    if ab.fetch_not(atomic.Ordering.Relaxed) { return 5; }
    if !ab.load(atomic.Ordering.Relaxed) { return 6; }

    // Rc/Arc try_unwrap, including non-Copy payloads and shared failure.
    var r = rc.Rc(i32).new(10);
    match r.try_unwrap() {
        Ok(v) => { if v != 10 { return 7; } }
        Err(_) => { return 8; }
    }
    const r2 = rc.Rc(NC).new(NC { v: 5 });
    const r3 = r2.clone();
    match r2.try_unwrap() {
        Ok(_) => { return 9; }
        Err(still) => {
            if still.get().v != 5 { return 10; }
        }
    }
    drop(r3);
    const a = rc.Arc(i32).new(11);
    match a.try_unwrap() {
        Ok(v) => { if v != 11 { return 11; } }
        Err(_) => { return 12; }
    }

    // Sync: into_inner consumes an owning payload without double-drop.
    var mtx = sync.Mutex(text.String).new(text.String.from_str("owned"));
    match mtx.lock() {
        Ok(g) => { if g.as_str() != "owned" { return 59; } }
        Err(_) => { return 60; }
    }
    var moved = mtx.into_inner();
    if moved.as_str() != "owned" { return 61; }
    var rwl = sync.RwLock(text.String).new(text.String.from_str("rw"));
    match rwl.read() {
        Ok(g) => { if g.as_str() != "rw" { return 62; } }
        Err(_) => { return 63; }
    }
    var moved2 = rwl.into_inner();
    if moved2.as_str() != "rw" { return 64; }

    // Vec: new methods, non-Copy pop, and resize/shrink_to_fit.
    var v: vec.Vec(i32) = vec.Vec.new();
    v.push(1);
    v.insert(0, 2);
    v.insert(2, 3);
    if v.len() != 3 || v[0] != 2 || v[2] != 3 { return 13; }
    if v.remove(1) != 1 { return 14; }
    v.resize(4, 7);
    if v.len() != 4 || v[3] != 7 { return 15; }
    v.shrink_to_fit();
    if v.capacity() < v.len() { return 16; }
    v.swap_remove(0);
    match v.last_mut() {
        Some(m) => { *m = 8; }
        None => { return 17; }
    }
    if v[v.len() - 1] != 8 { return 18; }
    var vs: vec.Vec(NC) = vec.Vec.new();
    vs.push(NC { v: 9 });
    match vs.pop() {
        Some(s) => { if s.v != 9 { return 19; } }
        None => { return 20; }
    }

    // Map indexing, HashMap with an alternate hasher, find/set.
    var m: map.Map(i32, i32) = map.Map.new();
    m[7] = 11;
    if m[7] != 11 { return 21; }
    m.set(7, 12);
    match m.find(&7) {
        Some(vp) => { if *vp != 12 { return 22; } }
        None => { return 23; }
    }
    var hm: map.HashMap(i32, i32, hash.Fnv1a64) = map.HashMap(i32, i32, hash.Fnv1a64).new();
    hm.insert(3, 9);
    if hm.get(&3) != 9 || hm[3] != 9 { return 24; }

    // str.cstr (fresh NUL-terminated literal, including a comptime subslice),
    // CStr.to_string, String.fmt and a custom Format operation named fmt.
    const c = text.cstr("hello");
    if c.as_str() != "hello" || c.len() != 5 { return 25; }
    const sub = text.cstr("hello world"[0..5]);
    if sub.as_str() != "hello" { return 26; }
    const st = sub.to_string();
    if st.as_str() != "hello" { return 27; }
    const sf = text.String.format(&st);
    if sf.as_str() != "hello" { return 28; }
    const pf: P = P { v: 5 };
    const psf = text.String.format(&pf);
    if psf.as_str() != "5" { return 29; }

    // time helpers.
    if !time.is_leap_year(2024) || time.is_leap_year(2023) { return 30; }
    if time.days_in_month(2024, 2) != 29 || time.days_in_month(2023, 2) != 28 { return 31; }
    if time.wall_resolution().as_nanos() == 0 { return 32; }

    // os.args_from_raw and raw_install/raw_restore.
    var a0: [3]u8 = ['h' as u8, 'i' as u8, 0];
    var a1: [4]u8 = ['y' as u8, 'o' as u8, 'u' as u8, 0];
    var raw_args: [2]ptr u8 = [raw_ptr(a0), raw_ptr(a1)];
    const parsed = unsafe { os.args_from_raw(2, raw_args[..]) };
    if parsed.len() != 2 { return 33; }
    match parsed.get(1) {
        Some(s) => { if s != "you" { return 34; } }
        None => { return 35; }
    }
    match unsafe { os.raw_install(os.Signal.Interrupt, quiet_handler) } {
        Ok(prev) => {
            match unsafe { os.raw_restore(prev) } {
                Ok(_) => { }
                Err(_) => { return 36; }
            }
        }
        Err(_) => { return 37; }
    }

    // io variadic print and dynamically sized BufReader/BufWriter buffers.
    var data: [5000]u8;
    var i: usize = 0;
    while i < 5000 { data[i] = (i % 251) as u8; i = i + 1; }
    var br = io.BufReader.with_capacity(5000, rw.SliceReader.new(data[..]));
    var one: [1]u8;
    match br.read(^one[0..1]) {
        Ok(n) => { if n != 1 || one[0] != 0 { return 38; } }
        Err(_) => { return 39; }
    }
    if br.buffered() != 4999 { return 40; }
    var br2 = io.BufReader.with_capacity(5000, rw.SliceReader.new(data[..]));
    {
        match br2.fill_buf() {
            Ok(sl) => { if sl.len != 5000 { return 56; } }
            Err(_) => { return 57; }
        }
    }
    br2.consume(10);
    if br2.buffered() != 4990 { return 58; }
    var outbuf: [5000]u8;
    var sw = rw.SliceWriter.new(^outbuf[0..5000]);
    var bw = io.BufWriter.with_capacity(5000, sw);
    var chunk: [4500]u8;
    chunk[0] = 7;
    chunk[4499] = 9;
    match bw.write(chunk[..]) {
        Ok(n) => { if n != 4500 { return 41; } }
        Err(_) => { return 42; }
    }
    match bw.into_inner() {
        Ok(w) => { if w.len() != 4500 { return 43; } }
        Err(_) => { return 44; }
    }
    if outbuf[0] != 7 || outbuf[4499] != 9 { return 45; }

    // GC intrinsics (the default linux target binds Boehm GC).
    const g: gc(i32) = gc.new(17);
    if *g != 17 { return 46; }
    const gz: gc(i32) = gc.zeroed(i32);
    if *gz != 0 { return 47; }
    match gc.try_new(i32, 19) {
        Ok(gt) => { if *gt != 19 { return 48; } }
        Err(_) => { return 49; }
    }
    const gb: gc(i32) = gc.from_box(box(23));
    if *gb != 23 { return 50; }
    const ga: gc([4]i32) = gc.new([1, 2, 3, 4]);
    if (*ga)[3] != 4 { return 51; }
    match gc.try_new([2]i32, [5, 6]) {
        Ok(gt) => { if (*gt)[1] != 6 { return 52; } }
        Err(_) => { return 53; }
    }
    const gta: gc(i32) = gc(i32).new(31);
    if *gta != 31 { return 65; }
    const gtz: gc(i64) = gc(i64).zeroed();
    if *gtz != 0 { return 66; }

    io.println("review", 42, true);
    return 0;
}
