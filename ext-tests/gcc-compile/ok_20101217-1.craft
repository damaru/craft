// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20101217-1.c
// tags: portable c89 needs-libc
// c-note: printf comes from cinclude stdio.h. The outer for loop is a
// c-note: while loop so cur_j/cur_i/cur_k can be sequenced by hand;
// c-note: the inner break statements keep their meaning.
use io = cinclude("stdio.h");
fn main() -> i32 {
    var cur_k: i32 = 0;
    var cur_j: i32 = 0;
    var cur_i: i32 = 28;
    var temp_data: [8]c_uchar = [0, ..];
    var Data_Size: c_uint = 20;
    cur_k = 0;
    while (cur_j < 7) {
        if (cur_j % 2 == 0) {
            temp_data[cur_k as usize] = 0;
            cur_k += 1;
        }
        if (cur_k == 7) {
            while (cur_k > 0) {
                if (cur_k > 2) {
                    var ch1: c_uchar = temp_data[(7 - cur_k) as usize];
                    var ch2: c_uchar = temp_data[(7 - cur_k + 1) as usize];
                    if (((ch1 == ('n' as c_uchar)) || (ch1 == ('N' as c_uchar))) && ((ch2 == ('a' as c_uchar)) || (ch2 == ('A' as c_uchar)))) {
                        break;
                    }
                }
                if (cur_k == 1) {
                    var ch3: c_uchar = temp_data[(7 - cur_k) as usize];
                    if ((ch3 == ('n' as c_uchar)) || (ch3 == ('N' as c_uchar))) {
                        break;
                    }
                }
                cur_k -= 1;
            }
            if (cur_k == 7) {
            } else {
                if (cur_k > 0) {
                    io.printf("dfjk");
                }
            }
        }
        cur_j += 1;
        cur_i += 1;
    }
    return 0;
}
