// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/ase.c
// tags: portable c89
// c-note: K&R definition normalized; all short-pointer indexing is
// c-note: inside unsafe with explicit casts; p[a]++ is sequenced as
// c-note: a read-modify-write. The bool result is cast to i32.
fn ase(p: ptr c_short) -> i32 {
    var a: i32 = 0;
    unsafe {
        a = p[1] as i32;
        p[2] = a as c_short;
    }
    var sa: c_short = a as c_short;
    if (sa != (0 as c_short)) {
        unsafe {
            var idx: usize = a as usize;
            p[idx] = (p[idx] + (1 as c_short)) as c_short;
        }
    }
    var eq: bool = a == 0;
    return eq as i32;
}
