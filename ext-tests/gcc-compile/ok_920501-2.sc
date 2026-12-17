// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/920501-2.c
// tags: portable c89
// c-note: The extern short arrays become zero-initialised var globals
// c-note: (no extern-object syntax); all reads are inside unsafe and
// c-note: the short indices are converted with as usize.
var distdata: [64][64]c_short = [[0, ..], ..];
var taxidata: [64][64]c_short = [[0, ..], ..];
var PieceList: [2][64]c_short = [[0, ..], ..];
fn ScoreKBNK(winner: c_short, king1: c_short, king2: c_short) -> i32 {
    var s: c_short = 0;
    unsafe {
        s = taxidata[king1 as usize][king2 as usize] + distdata[PieceList[winner as usize][1] as usize][king2 as usize];
    }
    return s as i32;
}
