// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/ffs-2.c
// tags: portable c89 needs-libc needs-cpp gcc-ext
// c-note: __builtin_ffs is rewritten as a plain first-set-bit scan.
// c-note: Both __INT_MAX__ table sections are taken (8 entries). The
// c-note: input field holds the u32 bit pattern of the C int values;
// c-note: 0x80000000, 0xa5a5a5a5, 0x5a5a5a5a and 0xcafe0000 are built as
// c-note: products of i32-sized literals. The table becomes a local
// c-note: array in main and NFFSTESTS folds to its length 8.
struct FfsTab { input: u32, output: i32 }
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn my_ffs(u0: u32) -> i32 {
    var u: u32 = u0;
    for (var k: i32 = 0; k < 32; k += 1) {
        if ((u & (1 as u32)) != (0 as u32)) {
            return k + 1;
        }
        u = u >> 1;
    }
    return 0;
}
fn main() -> i32 {
    var tab: [8]FfsTab = [FfsTab { input: (2147483647 as u32) + (1 as u32), output: 32 }, FfsTab { input: (42405 as u32) * (65536 as u32) + (42405 as u32), output: 1 }, FfsTab { input: (23130 as u32) * (65536 as u32) + (23130 as u32), output: 2 }, FfsTab { input: (51966 as u32) * (65536 as u32), output: 18 }, FfsTab { input: 32768 as u32, output: 16 }, FfsTab { input: 42405 as u32, output: 1 }, FfsTab { input: 23130 as u32, output: 2 }, FfsTab { input: 3232 as u32, output: 6 }];
    for (var i: i32 = 0; i < 8; i += 1) {
        if (my_ffs(tab[i].input) != tab[i].output) {
            abort();
        }
    }
    exit(0);
    return 0;
}
