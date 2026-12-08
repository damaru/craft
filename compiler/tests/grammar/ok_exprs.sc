// xfail: ported prototype case; parser gap recorded for the M1c fix batch
// grammar.md 2.8-2.10: every primary and postfix form (parse only; the dump is the golden).
struct P { x: i32, y: i32 }

fn all(a: i32, b: i32, f: i32, m: i32) -> i32 {
    const lit0 = null;
    const grp = (a + b) * 2;
    const tup = (a, b);
    const tup3 = (a, (b, f), m,);
    const arr = [3]i32{ 1, 2, 3 };
    const arr2 = [2][2]i32{ [2]i32{ 1, 2 }, [2]i32{ 3, 4 } };
    const arr0 = [0]i32{};
    const arrp = [1]&P{ &sl };
    const cl0 = () => 1;
    const cl1 = (x) => x + 1;
    const cl2 = (x: i32, var y: i32) -> i32 => { return x; };
    const cl3 = (x) use [a, &b, ^f] => x;
    const cl4 = () use [] -> i32 => 7;
    const cl5 = (x,) => x;
    const ife = if a < b { 1 } else { 2 };
    const mat = match a { 1 => { f(); } default => { f(); } };
    const blk = { f(); };
    const uns = unsafe { f(); };
    const sl = P { x: 1, y: 2 };
    const gs = Map(K, V) { entries: f(), index: g(8) };
    const qs = geo.Point { x: 1, y: 2 };
    const gs0 = Pair(i32, i32) {};
    f(sizeof2(T), alloc_zeroed([0]i32), g([]u8), h([4]u8), k(_), l((i32, i32) -> bool), m(&[]u8), n(^[]u8));
    f(v, Vec(u8), Vec(u8).new(), [1, 2], [3]i32{ 1, 2, 3 }, (a) => a, (a, b) => a);
    f(a,);
    x.m(a, b);
    x.y.m();
    f(a).m(b).n;
    const t1 = start f(a);
    const t2 = spawn g(&cfg, "b");
    const w = when (a == 1) { f(); } else { g(); };
    select {
        r = jobs.recv() => { f(); }
        out.send(item) => { f(); }
        s = out2.send(x) => { f(); }
        timeout(250ms) => { f(); }
        cancelled => { f(); }
        default => { f(); }
    }
    const sel = select { jobs.recv() => { f(); } };
    const sc = scope { f(); };
    const list = 1;
    const map = list[0];
    match (a, b) {
        (Ok(Ok(x)), Ok(Ok(y))) => { f(); }
        Option.Some(res) if (res) => { f(); }
        Shape.Rect { w, h: hh, .. } => { f(); }
        1 | 2 => { f(); }
        -5..=5 => { f(); }
        _ => { f(); }
    }
    return 0;
}
