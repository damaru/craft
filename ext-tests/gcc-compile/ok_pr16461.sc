// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr16461.c
// tags: portable c89
// c-note: for (;;) { ...; break; } becomes while (true) with the same
// c-note: break; the DVDinput_read prototype is extern "C".
extern "C" {
    fn DVDinput_read(block_count: i32) -> i32;
}
fn DVDReadBlocksPath(offset: i32, block_count: i32) -> i32 {
    var ret: i32 = 0;
    var ret2: i32 = 0;
    while (true) {
        if (offset != 0) {
            ret = DVDinput_read(block_count);
        } else {
            ret2 = DVDinput_read(block_count);
        }
        break;
    }
    return ret + ret2;
}
