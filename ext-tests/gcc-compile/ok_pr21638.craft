// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr21638.c
// tags: portable c89
// c-note: the HASHHDR typedef is folded to the struct name hashhdr.
// c-note: ((char *)&elem)[0/1] is formed by byte offsets (4*i and
// c-note: 4*i+1) from the element addresses inside unsafe.
struct hashhdr {
    bitmaps: [32]i32
}
fn swap_header_copy(srcp: ptr hashhdr, destp: ptr hashhdr) -> void {
    for (var i: i32 = 0; i < 32; i += 1) {
        unsafe {
            var sb: ptr c_char = (&((*srcp).bitmaps[0])) as ptr c_char;
            var db: ptr c_char = (&((*destp).bitmaps[0])) as ptr c_char;
            var soff: usize = (i as usize) * (4 as usize) + (1 as usize);
            var doff: usize = (i as usize) * (4 as usize);
            var sp: ptr c_char = sb + soff;
            var dp: ptr c_char = db + doff;
            *dp = *sp;
        }
    }
}
fn flush_meta(whdrp1: ptr hashhdr) -> i32 {
    var whdr: hashhdr = hashhdr { bitmaps: [0, ..] };
    var whdrp: ptr hashhdr = (&whdr) as ptr hashhdr;
    swap_header_copy(whdrp1, whdrp);
    return 0;
}
