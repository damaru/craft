// source: refs/c-testsuite/tests/single-exec/00034.c
// tags: portable c89
// review: ok
// c-note: while(1)/for(;;)/do-while(1) written as while(true); the do-while
// keeps its condition check at the bottom
fn main() -> i32 {
    var x: i32 = 0;
    x = 0;
    while (true) { break; }
    while (true) {
        if (x == 5) { break; }
        x = x + 1;
        continue;
    }
    while (true) {
        if (x == 10) { break; }
        x = x + 1;
        continue;
    }
    while (true) {
        if (x == 15) { break; }
        x = x + 1;
        continue;
        if (!(true)) { break; }
    }
    return x - 15;
}
