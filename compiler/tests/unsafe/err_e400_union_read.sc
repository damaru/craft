// expect: E400 line 8 col 13
// q: Q83
// Spec §12.3: reading a field of an untagged union is an `unsafe` operation;
// writing one is not.
union Bits { i: u32, f: f32 }

fn read(b: ref(Bits)) -> u32 {
    return b.i;
}

fn write(b: mut(Bits)) -> void {
    b.i = 1;
}
