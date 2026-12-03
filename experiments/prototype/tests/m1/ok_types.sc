// type constructors: paren and prefix forms, arrays, slices, lifetimes
const N: u64 = 8;

struct Holder {
    p: ptr u8,
    q: ptr(ptr u8),
    o: own Holder,
    g: gc u8,
    r: ref(a, u8),
    m: mut(u8),
    s: slice(u8),
    sm: slice_mut(_, u8),
    arr: array(u8),
    fa: [N]u32,
    fs: []i16,
    pa: ptr [N]u8,
    nm: Holder
}

fn first(a: lifetime, s: slice(a, u8), o: own(u8)) -> ref(a, u8) {
    const v: ref(a, u8) = &s[0];
    return v;
}

fn sizes(x: []u8, y: [4]u8, z: ptr u8) -> u64 {
    return x.len + 4;
}
