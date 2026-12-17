// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20011126-2.c
// tags: portable c89
// c-note: function test is renamed test_fn because test is a SafeC keyword;
// c-note: the string literal "aab" becomes a local char array; *out++ and
// c-note: *in++ are split into store then pointer increment; while (1) becomes
// c-note: while true; local in is renamed ip because in is a reserved word.
fn test_fn(inp: ptr const c_char, outp: ptr c_char) -> ptr const c_char {
    var ip: ptr const c_char = inp;
    var out: ptr c_char = outp;
    unsafe {
        while true {
            if *ip == ('a' as c_char) {
                var p: ptr const c_char = ip + 1;
                while *p == ('x' as c_char) {
                    p = p + 1;
                }
                if *p == ('b' as c_char) {
                    return p;
                }
                while ip < p {
                    *out = *ip;
                    out = out + 1;
                    ip = ip + 1;
                }
            }
        }
    }
    return inp;
}

fn main() -> i32 {
    var src: [4]c_char = ['a' as c_char, 'a' as c_char, 'b' as c_char, 0 as c_char];
    var out: [4]c_char = [0 as c_char, ..];
    test_fn((&src[0]) as ptr const c_char, (&out[0]) as ptr c_char);
    return 0;
}
