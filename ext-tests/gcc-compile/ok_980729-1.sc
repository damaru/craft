// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/980729-1.c
// tags: portable c89
// c-note: the empty do{}while(0) is dropped. The array is renamed
// c-note: str_arr (str is a SafeC type). str[c1++] = c is sequenced:
// c-note: the old index is taken and c1 stepped first. regex_compile
// c-note: falls off the end in C; a return 0 is added.
fn regex_compile() -> i32 {
    var c: i32 = 0;
    var c1: i32 = 0;
    var str_arr: [7]c_char = [0, ..];
    c1 = 0;
    while (true) {
        if (c1 == 6) {
            break;
        }
        var cur: i32 = c1;
        c1 = c1 + 1;
        str_arr[cur] = c as c_char;
    }
    return 0;
}
