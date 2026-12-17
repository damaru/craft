// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr41646.c
// tags: portable c89
// c-note: bar is a declaration-only extern "C" fn. Arithmetic is done
// c-note: in i32 with explicit as casts; writes through a are in unsafe.
struct A {
    a: c_ulong
}
struct B {
    b: c_ushort,
    c: c_ushort,
    d: c_ushort
}
extern "C" {
    fn bar(a: c_ulong) -> B;
}
fn foo(a: ptr c_char, x: ptr A) -> ptr c_char {
    var av: c_ulong = 0;
    unsafe {
        av = (*x).a;
    }
    var bv: B = bar(av);
    var c: c_uchar = 0;
    var d: c_ushort = 0;
    unsafe {
        a[3 as usize] = (((bv.b as i32) % 10) + 48) as c_char;
    }
    d = ((bv.b as i32) / 10) as c_ushort;
    unsafe {
        a[2 as usize] = (((d as i32) % 10) + 48) as c_char;
    }
    d = ((d as i32) / 10) as c_ushort;
    unsafe {
        a[1 as usize] = (((d as i32) % 10) + 48) as c_char;
        a[0 as usize] = ((((d as i32) / 10) % 10) + 48) as c_char;
        a[4 as usize] = 46 as c_char;
    }
    c = bv.c as c_uchar;
    unsafe {
        a[6 as usize] = (((c as i32) % 10) + 48) as c_char;
        a[5 as usize] = ((((c as i32) / 10) % 10) + 48) as c_char;
        a[7 as usize] = 46 as c_char;
    }
    c = bv.d as c_uchar;
    unsafe {
        a[9 as usize] = (((c as i32) % 10) + 48) as c_char;
        a[8 as usize] = ((((c as i32) / 10) % 10) + 48) as c_char;
    }
    unsafe {
        return a + (10 as usize);
    }
    return null;
}
