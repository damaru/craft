// Runtime coverage for std/dyn: constructors, tags, accessors, conversions,
// containers, iteration, indexing, dynamic helpers, callable/host values.
use d = include(std/dyn.sc);
use io = cinclude("stdio.h");

fn add_one(args: []d.Dyn) -> d.Dyn {
    if args.len != 1 { return d.Dyn.nil(); }
    match args[0].try_as_i64() {
        Some(v) => { return d.Dyn.from_i64(v + 1); }
        None => { return d.Dyn.nil(); }
    }
}

fn host_invoke(p: ptr void, name: str, args: []d.Dyn) -> d.Dyn {
    const _ = p; const _ = name; const _ = args;
    return d.Dyn.from_i64(123 as i64);
}
fn host_finalize(p: ptr void) -> void { const _ = p; }

fn main() -> i32 {
    const n: d.Dyn = d.Dyn.nil();
    const b: d.Dyn = d.Dyn.from(true);
    const i: d.Dyn = d.Dyn.from(41 as i64);
    const f: d.Dyn = d.Dyn.from(2.5);
    const s: d.Dyn = d.Dyn.from("hi");
    var li: d.Dyn = d.Dyn.list();
    var mp: d.Dyn = d.Dyn.map();
    var t1: i32 = 0; var t2: i32 = 0; var t3: i32 = 0;
    match b.try_as_i64() { Some(_) => { t1 = 1; } None => { } }
    match i.try_as_bool() { Some(_) => { t2 = 1; } None => { } }
    match f.try_as_f64() { Some(_) => { t3 = 1; } None => { } }
    var t4: i32 = 0;
    match s.try_as_str() { Some(x) => { if x.len == 2 { t4 = 1; } } None => { } }
    var t5: i32 = 0;
    match i.try_as_str() { Some(_) => { } None => { t5 = 1; } }
    unsafe {
        io.printf("tags=%d %d %d %d %d %d %d\n", n.tag() as i32, b.tag() as i32, i.tag() as i32, f.tag() as i32, s.tag() as i32, li.tag() as i32, mp.tag() as i32);
        io.printf("vals=%d %lld %.2f %zu %d %lld\n", b.as_bool() as i32, i.as_i64() as c_longlong, f.as_f64(), s.as_str().len, n.is_null() as i32, i.to_f64() as c_longlong);
        io.printf("try=%d %d %d %d %d\n", t1, t2, t3, t4, t5);
    }
    match d.i64_from_dyn(i) { Ok(v) => { unsafe { io.printf("fd_i=%lld ", v as c_longlong); } } Err(_) => { return 1; } }
    match d.u64_from_dyn(d.Dyn.from(-1 as i64)) { Ok(_) => { return 2; } Err(e) => { unsafe { io.printf("fd_o=%d:%s ", e.kind as i32, e.field); } } }
    match d.bool_from_dyn(b) { Ok(v) => { unsafe { io.printf("fd_b=%d\n", v as i32); } } Err(_) => { return 3; } }
    match d.f64_from_dyn(i) { Ok(v) => { unsafe { io.printf("fd_f=%d\n", (v == 41.0) as i32); } } Err(_) => { return 4; } }

    li.push(d.Dyn.from(10 as i64));
    li.push(d.Dyn.from(20 as i64));
    li.insert_at(1, d.Dyn.from(15 as i64));
    li.set(d.Dyn.from(0 as i64), d.Dyn.from(9 as i64));
    var p1: i64 = 0; var p2: i64 = 0; var p3: i64 = 0;
    match li.at(d.Dyn.from(1 as i64)) { Some(v) => { p1 = v.as_i64(); } None => { } }
    match li.pop() { Some(v) => { p2 = v.as_i64(); } None => { } }
    match li.remove(d.Dyn.from(0 as i64)) { Some(v) => { p3 = v.as_i64(); } None => { } }
    unsafe { io.printf("list len=%zu at1=%lld pop=%lld rem=%lld has=%d\n", li.len(), p1 as c_longlong, p2 as c_longlong, p3 as c_longlong, li.has(d.Dyn.from(7 as i64)) as i32); }

    mp.set(d.Dyn.str_copy("a"), d.Dyn.from(1 as i64));
    mp.set(d.Dyn.str_copy("b"), d.Dyn.from(2 as i64));
    mp.set(d.Dyn.str_copy("a"), d.Dyn.from(9 as i64));
    var rem: i64 = 0;
    match mp.remove(d.Dyn.str_copy("b")) { Some(v) => { rem = v.as_i64(); } None => { } }
    unsafe {
        io.printf("map len=%zu hasa=%d geta=%lld keys=%zu rem=%lld\n", mp.len(), mp.has(d.Dyn.str_copy("a")) as i32, mp.get(d.Dyn.str_copy("a")).as_i64() as c_longlong, mp.keys().len(), rem as c_longlong);
    }

    const fnv: d.Dyn = d.Dyn.from_fn(add_one);
    const ar: [1]d.Dyn = [i];
    const res: d.Dyn = fnv.call(ar[..]);
    unsafe {
        io.printf("fn tag=%d call=%lld\n", fnv.tag() as i32, res.as_i64() as c_longlong);
        io.printf("ops=%lld %lld %lld %lld %lld %d %d %d\n",
                  d.dyn_sub(d.Dyn.from(5 as i64), d.Dyn.from(2 as i64)).as_i64() as c_longlong,
                  d.dyn_mul(d.Dyn.from(3 as i64), d.Dyn.from(4 as i64)).as_i64() as c_longlong,
                  d.dyn_div(d.Dyn.from(20 as i64), d.Dyn.from(4 as i64)).as_i64() as c_longlong,
                  d.dyn_rem(d.Dyn.from(7 as i64), d.Dyn.from(4 as i64)).as_i64() as c_longlong,
                  d.dyn_neg(d.Dyn.from(5 as i64)).as_i64() as c_longlong,
                  d.dyn_le(d.Dyn.from(2 as i64), d.Dyn.from(2.0)) as i32,
                  d.dyn_eq(d.Dyn.from(2 as i64), d.Dyn.from(2.0)) as i32,
                  d.dyn_truthy(d.Dyn.from(0 as i64)) as i32);
    }
    var it: d.DynIter = li.iter();
    var sum: i64 = 0; var cnt: usize = 0;
    while true { match it.next() { Some(v) => { sum = sum + v.as_i64(); cnt = cnt + 1; } None => { break; } } }
    var mit: d.DynIter = mp.iter();
    var kn: usize = 0;
    while true { match mit.next() { Some(k) => { kn = kn + k.as_str().len; } None => { break; } } }
    const cp: d.Dyn = li.deep_copy();
    const os: str = "abc";
    var scnt: usize = 0;
    var sit: d.DynIter = d.Dyn.str_copy(os).iter();
    while true { match sit.next() { Some(v) => { scnt = scnt + 1; } None => { break; } } }
    unsafe { io.printf("iter=%lld cnt=%zu mapkeys=%zu copy=%zu strcnt=%zu\n", sum as c_longlong, cnt, kn, cp.len(), scnt); }

    const dl: d.DynList = d.DynList.new();
    dl.push(d.Dyn.from(7 as i64));
    var dlv: i64 = 0;
    match dl.get(0) { Ok(v) => { dlv = v.as_i64(); } Err(_) => { return 5; } }
    const dm: d.DynMap = d.DynMap.new();
    dm.set("k", d.Dyn.from(8 as i64));
    var dmv: i64 = 0;
    match dm.entry(0) { Some((k, v)) => { if k == "k" { dmv = v.as_i64(); } } None => { return 6; } }
    unsafe { io.printf("compat=%lld %zu %lld\n", dlv as c_longlong, dl.to_dyn().len(), dmv as c_longlong); }

    const vt: d.HostVtable = d.HostVtable { invoke: host_invoke, finalize: host_finalize };
    var cell: i64 = 7;
    const hp: ptr void = (&cell) as ptr void;
    const vp: ptr const d.HostVtable = (&vt) as ptr const d.HostVtable;
    const host: d.Dyn = unsafe { d.Dyn.host(hp, vp) };
    const hargs: [1]d.Dyn = [d.Dyn.nil()];
    const hres: d.Dyn = host.invoke("ping", hargs[..]);
    const base: i64 = 100;
    const cl: gc(([]d.Dyn) -> d.Dyn) = (args: []d.Dyn) use [base] -> d.Dyn => d.Dyn.from_i64(base + 1);
    const cv: d.Dyn = d.Dyn.from_closure(cl);
    const cval: i64 = cv.call(hargs[..]).as_i64();
    unsafe {
        io.printf("host=%d %lld\n", host.tag() as i32, hres.as_i64() as c_longlong);
        io.printf("closure=%lld\n", cval as c_longlong);
    }
    return 0;
}
