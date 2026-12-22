// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/930126-1.c
// tags: portable c89
// c-note: T/Tchar become type aliases for c_uint/c_char. The
// c-note: prototype-only declarations (mt, ms, mv, cons, decl and
// c-note: L92..L1) become one extern C block; static on Ldata is
// c-note: dropped. Pointer-to-integer and integer-to-pointer
// c-note: casts, pointer arithmetic and all indexing/dereferences
// c-note: are inside unsafe; the repeated ((T *)((tO0 & 0x3FF) |
// c-note: 0x400))[n] stores go through a temp pointer tp. String
// c-note: literals are passed to the extern C char * parameters.
type T = c_uint;
type Tchar = c_char;
extern "C" {
    fn mt(a: c_long, b: ptr c_char) -> T;
    fn ms(a: c_long, b: ptr c_char) -> T;
    fn mv(a: c_long, b: T, c: Tchar) -> T;
    fn cons(a: T, b: T) -> T;
    fn decl(h: (ptr T) -> ptr T, s: ptr c_char) -> T;
    fn L92(p: ptr T) -> ptr T;
    fn L15(p: ptr T) -> ptr T;
    fn L14(p: ptr T) -> ptr T;
    fn L13(p: ptr T) -> ptr T;
    fn L12(p: ptr T) -> ptr T;
    fn L11(p: ptr T) -> ptr T;
    fn L10(p: ptr T) -> ptr T;
    fn L9(p: ptr T) -> ptr T;
    fn L8(p: ptr T) -> ptr T;
    fn L7(p: ptr T) -> ptr T;
    fn L6(p: ptr T) -> ptr T;
    fn L5(p: ptr T) -> ptr T;
    fn L4(p: ptr T) -> ptr T;
    fn L3(p: ptr T) -> ptr T;
    fn L2(p: ptr T) -> ptr T;
    fn L1(p: ptr T) -> ptr T;
}
fn Ldata(my_pc: ptr T) -> ptr T {
    var cc: i32 = 0;
    var ccv: T = 0;
    unsafe {
        ccv = ((*my_pc >> (16 as c_uint)) & (255 as c_uint));
    }
    cc = ccv as i32;
    var B92: T = 0;
    var B91: T = 0;
    var B90: T = 0;
    var B15: T = 0;
    var B14: T = 0;
    var B13: T = 0;
    var B12: T = 0;
    var B11: T = 0;
    var B10: T = 0;
    var B9: T = 0;
    var B8: T = 0;
    var B7: T = 0;
    var B6: T = 0;
    var B5: T = 0;
    var B4: T = 0;
    var B3: T = 0;
    var B2: T = 0;
    var B1: T = 0;
    var tO7: T = 0;
    var tO6: T = 0;
    var tO5: T = 0;
    var tO4: T = 0;
    var tO3: T = 0;
    var tO2: T = 0;
    var tO1: T = 0;
    var tO0: T = 0;
    var object: T = mv(168, 0, (1 as Tchar));
    var cb: ptr T = null;
    unsafe {
        cb = (((object & (1023 as c_uint)) | (1024 as c_uint)) as ptr T);
    }
    tO0 = mv(92, 0, (1 as Tchar));
    B92 = decl(L92, "");
    B15 = decl(L15, "");
    B14 = decl(L14, "");
    B13 = decl(L13, "");
    B12 = decl(L12, "");
    B11 = decl(L11, "");
    B10 = decl(L10, "");
    B9 = decl(L9, "");
    B8 = decl(L8, "");
    B7 = decl(L7, "");
    B6 = decl(L6, "");
    B5 = decl(L5, "");
    B4 = decl(L4, "");
    B3 = decl(L3, "");
    B2 = decl(L2, "");
    B1 = decl(L1, "");
    unsafe {
        cb[19 as usize] = ((((cc as c_uint) & (255 as c_uint)) << (16 as c_uint)) | ((9 as c_uint) & (255 as c_uint)));
        cb[21 as usize] = ((((cc as c_uint) & (255 as c_uint)) << (16 as c_uint)) | ((10 as c_uint) & (255 as c_uint)));
        cb[23 as usize] = ((((cc as c_uint) & (255 as c_uint)) << (16 as c_uint)) | ((11 as c_uint) & (255 as c_uint)));
        cb[25 as usize] = ((((cc as c_uint) & (255 as c_uint)) << (16 as c_uint)) | ((12 as c_uint) & (255 as c_uint)));
        cb[27 as usize] = ((((cc as c_uint) & (255 as c_uint)) << (16 as c_uint)) | ((13 as c_uint) & (255 as c_uint)));
        cb[29 as usize] = ((((cc as c_uint) & (255 as c_uint)) << (16 as c_uint)) | ((14 as c_uint) & (255 as c_uint)));
        cb[31 as usize] = ((((cc as c_uint) & (255 as c_uint)) << (16 as c_uint)) | ((15 as c_uint) & (255 as c_uint)));
        cb[35 as usize] = ((((cc as c_uint) & (255 as c_uint)) << (16 as c_uint)) | ((17 as c_uint) & (255 as c_uint)));
        cb[36 as usize] = (((26 as c_uint) << (26 as c_uint)) | ((((57 as c_uint) << (26 as c_uint)) | (1 as c_uint)) & (1023 as c_uint)));
        cb[39 as usize] = ms(24, "");
        cb[41 as usize] = (((26 as c_uint) << (26 as c_uint)) | ((((57 as c_uint) << (26 as c_uint)) | (1 as c_uint)) & (1023 as c_uint)));
        cb[44 as usize] = 3;
        cb[46 as usize] = 2;
        cb[48 as usize] = 3;
        cb[50 as usize] = 6;
        cb[52 as usize] = 4;
        cb[146 as usize] = tO0;
        var tp: ptr T = (((tO0 & (1023 as c_uint)) | (1024 as c_uint)) as ptr T);
        tp[92 as usize] = B1;
        tp[91 as usize] = B2;
        tp[2 as usize] = B90;
        tp[2 as usize] = B91;
        tp[1 as usize] = B92;
        var pp6: ptr T = (((B6 & (1023 as c_uint)) | (1024 as c_uint)) as ptr T);
        pp6 = pp6 + 3;
        cb[58 as usize] = (10240 as c_uint) | (pp6 as c_uint);
        var pp7: ptr T = (((B7 & (1023 as c_uint)) | (1024 as c_uint)) as ptr T);
        pp7 = pp7 + 3;
        cb[57 as usize] = (10240 as c_uint) | ((pp7 as c_uint) & (~(3072 as c_uint)));
        var pp8: ptr T = (((B8 & (1023 as c_uint)) | (1024 as c_uint)) as ptr T);
        pp8 = pp8 + 3;
        cb[56 as usize] = (10240 as c_uint) | ((pp8 as c_uint) & (~(3072 as c_uint)));
        var pp9: ptr T = (((B9 & (1023 as c_uint)) | (1024 as c_uint)) as ptr T);
        pp9 = pp9 + 3;
        cb[55 as usize] = (10240 as c_uint) | ((pp9 as c_uint) & (~(3072 as c_uint)));
    }
    tO7 = mv(8, 0, (1 as Tchar));
    tO4 = ms(9, "");
    tO3 = mv(58, 0, (1 as Tchar));
    tO6 = ms(4, "");
    tO2 = mv(4, 0, (1 as Tchar));
    tO5 = ms(4, "");
    tO1 = mv(28, 0, (1 as Tchar));
    unsafe {
        cb[165 as usize] = tO1;
        cb[163 as usize] = cons(ms(10, ""), cons(tO5, 0));
        cb[162 as usize] = cons(1, cons(2, 0));
        cb[150 as usize] = cons(1, cons(2, cons(3, cons(4, cons(5, cons(6, 0))))));
        cb[148 as usize] = tO7;
    }
    return cb;
}
