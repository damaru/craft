// Runtime test for Vec slice views: as_slice/as_slice_mut and range
// indexing v[lo..hi], ^v[lo..hi], including open ranges.
use vec = include(std/vec.sc);
use io = cinclude("stdio.h");

fn main() -> i32 {
    var v: vec.Vec(i32) = vec.Vec(i32).new();
    v.push(10);
    v.push(20);
    v.push(30);
    v.push(40);

    const s = v.as_slice();
    unsafe { io.printf("as=%zu:%d:%d\n", s.len, s[0], s[3]); }

    const r = v[1..3];
    unsafe { io.printf("r=%zu:%d:%d\n", r.len, r[0], r[1]); }

    var m = ^v[1..3];
    m[0] = 200;
    m[1] = 300;
    unsafe { io.printf("m=%zu:%d:%d\n", m.len, v[1], v[2]); }

    const head = v[..2];
    const tail = v[2..];
    const all = v[..];
    unsafe { io.printf("open=%zu:%d:%zu:%d:%zu\n", head.len, head[1], tail.len, tail[1], all.len); }

    var mm = v.as_slice_mut();
    mm[3] = 400;
    unsafe { io.printf("mut=%zu:%d\n", mm.len, v[3]); }

    var ev: vec.Vec(i32) = vec.Vec(i32).new();
    const es = ev.as_slice();
    const er = ev[0..0];
    var em = ^ev[0..0];
    unsafe { io.printf("empty=%zu:%zu:%zu\n", es.len, er.len, em.len); }
    return 0;
}
