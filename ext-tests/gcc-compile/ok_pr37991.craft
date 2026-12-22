// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr37991.c
// tags: portable c89
// c-note: the Int32 typedef folds to i32. for(;;) is while(true).
extern "C" {
    fn use_it(x: i32) -> void;
}
fn FindAndReadSignature(processedSize: i32) -> void {
    var numPrevBytes: i32 = 1;
    while (true) {
        var numBytesInBuffer: i32 = numPrevBytes + processedSize;
        var numTests: i32 = numBytesInBuffer - 1;
        use_it(numTests);
        numPrevBytes = numBytesInBuffer - numTests;
    }
}
