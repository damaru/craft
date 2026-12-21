// q: Q202
// flags: --simd=vector_size --cc-flag=-O2
// Native comparisons produce the portable byte-lane mask; select/all/any and
// mask bitwise ops agree across types and lane counts.
fn check_f32() -> i32 {
    var z: vec(f32, 8);
    var data: [8]f32 = [..];
    data[0] = 1.0; data[1] = 2.0; data[2] = 3.0; data[3] = 4.0;
    data[4] = 5.0; data[5] = 6.0; data[6] = 7.0; data[7] = 8.0;
    const s: []f32 = data[..];
    const ix: usize = 0;
    const v: vec(f32, 8) = z.load(s, ix);
    const thresh: vec(f32, 8) = z.splat(4.5);
    const lt: mask(8) = v < thresh;
    const gt: mask(8) = v > thresh;
    const eq: mask(8) = v == v;
    if !lt.any() || !gt.any() || !eq.all() { return 1; }
    const le: mask(8) = v <= thresh;
    const ge: mask(8) = v >= thresh;
    if !le.any() || !ge.any() { return 2; }
    const sel: vec(f32, 8) = v.select(lt, thresh);
    const sa: [8]f32 = sel.to_array();
    if sa[0] != 1.0 || sa[4] != 4.5 || sa[7] != 4.5 { return 3; }
    const nlt: mask(8) = !lt;
    if !nlt.any() || nlt.all() { return 4; }
    if !(lt || gt).all() { return 5; }
    if (lt && gt).any() { return 6; }
    const ne: mask(8) = v != thresh;
    if !ne.all() { return 7; }
    return 0;
}

fn check_int() -> i32 {
    var z: vec(i32, 4);
    var data: [4]i32 = [10, 20, 30, 40];
    const s: []i32 = data[..];
    const ix: usize = 0;
    const v: vec(i32, 4) = z.load(s, ix);
    const t: vec(i32, 4) = z.splat(20);
    const lt: mask(4) = v < t;
    const eq: mask(4) = v == t;
    const picked: vec(i32, 4) = v.select(lt, t);
    const pa: [4]i32 = picked.to_array();
    if pa[0] != 10 || pa[1] != 20 || pa[3] != 20 { return 10; }
    if !eq.any() { return 11; }
    const bits: mask(4) = lt ^ eq;
    if !bits.any() || bits.all() { return 12; }
    return 0;
}

fn check_small() -> i32 {
    var z: vec(f32, 2);
    const a: vec(f32, 2) = z.splat(1.0);
    const b: vec(f32, 2) = z.splat(2.0);
    const m: mask(2) = a < b;
    if !m.all() { return 20; }
    const v: vec(f32, 2) = a.select(m, b);
    const arr: [2]f32 = v.to_array();
    if arr[1] != 1.0 { return 21; }
    return 0;
}

fn main() -> i32 {
    const r1: i32 = check_f32();
    if r1 != 0 { return r1; }
    const r2: i32 = check_int();
    if r2 != 0 { return r2; }
    const r3: i32 = check_small();
    if r3 != 0 { return r3; }
    return 0;
}
