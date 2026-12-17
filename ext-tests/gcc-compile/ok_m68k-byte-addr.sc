// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/m68k-byte-addr.c
// tags: portable c89 needs-cpp
// c-note: the REPEAT(DECLARE/READ/INC/WRITE1/WRITE2) macro expansions are
// c-note: written out for indexes 0..8. extern volatile unsigned char x[]
// c-note: becomes a defined 9-element var array (SafeC has no extern data
// c-note: declarations, TI-43) and its reads/writes are inside unsafe.
var x: [9]c_uchar = [0, ..];
fn foo() -> void {
    var orig0: c_uchar = 0;
    var orig1: c_uchar = 0;
    var orig2: c_uchar = 0;
    var orig3: c_uchar = 0;
    var orig4: c_uchar = 0;
    var orig5: c_uchar = 0;
    var orig6: c_uchar = 0;
    var orig7: c_uchar = 0;
    var orig8: c_uchar = 0;
    var inc0: c_uchar = 0;
    var inc1: c_uchar = 0;
    var inc2: c_uchar = 0;
    var inc3: c_uchar = 0;
    var inc4: c_uchar = 0;
    var inc5: c_uchar = 0;
    var inc6: c_uchar = 0;
    var inc7: c_uchar = 0;
    var inc8: c_uchar = 0;
    unsafe {
        orig0 = x[0];
        orig1 = x[1];
        orig2 = x[2];
        orig3 = x[3];
        orig4 = x[4];
        orig5 = x[5];
        orig6 = x[6];
        orig7 = x[7];
        orig8 = x[8];
    }
    unsafe {
        inc0 = (orig0 + 1) as c_uchar;
        inc1 = (orig1 + 1) as c_uchar;
        inc2 = (orig2 + 1) as c_uchar;
        inc3 = (orig3 + 1) as c_uchar;
        inc4 = (orig4 + 1) as c_uchar;
        inc5 = (orig5 + 1) as c_uchar;
        inc6 = (orig6 + 1) as c_uchar;
        inc7 = (orig7 + 1) as c_uchar;
        inc8 = (orig8 + 1) as c_uchar;
    }
    unsafe {
        x[0] = orig0;
        x[1] = orig1;
        x[2] = orig2;
        x[3] = orig3;
        x[4] = orig4;
        x[5] = orig5;
        x[6] = orig6;
        x[7] = orig7;
        x[8] = orig8;
    }
    unsafe {
        x[0] = inc0;
        x[1] = inc1;
        x[2] = inc2;
        x[3] = inc3;
        x[4] = inc4;
        x[5] = inc5;
        x[6] = inc6;
        x[7] = inc7;
        x[8] = inc8;
    }
}
