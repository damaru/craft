// source: refs/tinycc/tests/tests2/35_sizeof.c
// tags: portable c89 needs-libc gcc-ext
// run: sizeof a : 1 1
// run: sizeof b : 2 2
// run: sizeof ii : 0
// run: sizeof kk : 4
// run: sizeof cc : 3
// run: len-of ll : 6
// run: sizeof ss : 12
// c-note: __WCHAR_TYPE__ ll[] = L"12345" becomes [6]i32 with the
// c-note: character codes; the flexible-array member of ss is
// c-note: dropped (sizeof ss stays 12).
use io = cinclude("stdio.h");
struct ss_s { a: i32, b: i32, c: i32 }
fn main() -> i32 {
    var a: c_char = 0 as c_char;
    var b: c_short = 0 as c_short;
    io.printf("sizeof a : %d %d\n", sizeof(c_char) as i32, sizeof(typeof(a)) as i32);
    io.printf("sizeof b : %d %d\n", sizeof(c_short) as i32, sizeof(typeof(b)) as i32);
    var ii: [0]i32 = [];
    io.printf("sizeof ii : %d\n", sizeof(typeof(ii)) as i32);
    var kk: [1]i32 = [1];
    io.printf("sizeof kk : %d\n", sizeof(typeof(kk)) as i32);
    var cc: [3]c_char = [49 as c_char, 50 as c_char, 0 as c_char];
    io.printf("sizeof cc : %d\n", sizeof(typeof(cc)) as i32);
    var ll: [6]i32 = [49, 50, 51, 52, 53, 0];
    io.printf("len-of ll : %d\n", (sizeof(typeof(ll)) / sizeof(i32)) as i32);
    var ss: [1]ss_s = [ss_s { a: 1, b: 2, c: 3 }];
    io.printf("sizeof ss : %d\n", sizeof(typeof(ss)) as i32);
    return 0;
}
