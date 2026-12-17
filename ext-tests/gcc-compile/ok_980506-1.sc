// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/980506-1.c
// tags: portable c89 gcc-ext
// c-note: dg lines (assemble/size32plus) are dropped. The extern
// c-note: tableentry arrays are concretized to one-element defined var
// c-note: arrays (extern data has no SafeC form). fetchByte is a K&R
// c-note: definition normalised to a typed fn with a var ptr-to-ptr
// c-note: parameter that it steps. All var-global and pointer accesses
// c-note: are inside unsafe. The goto nextbyte loop is rewritten as an
// c-note: inner fetch/decode loop; fetchByte calls on the action==0
// c-note: path repeat the fetch exactly as the label did.
struct tableentry {
    length: c_ushort,
    code: c_ushort,
    runlen: c_short
}
var TIFFFax2DMode: [20][256]c_uchar = [[0, ..], ..];
var TIFFFax2DNextState: [20][256]c_uchar = [[0, ..], ..];
var TIFFFaxUncompAction: [20][256]c_uchar = [[0, ..], ..];
var TIFFFaxUncompNextState: [20][256]c_uchar = [[0, ..], ..];
var TIFFFax1DAction: [230][256]c_uchar = [[0, ..], ..];
var TIFFFax1DNextState: [230][256]c_uchar = [[0, ..], ..];
var TIFFFaxWhiteCodes: [1]tableentry = [tableentry { length: 0, code: 0, runlen: 0 }];
var TIFFFaxBlackCodes: [1]tableentry = [tableentry { length: 0, code: 0, runlen: 0 }];
var sp_data: c_short = 0;
var sp_bit: c_short = 0;
fn fetchByte(var inbuf: ptr ptr c_uchar) -> c_uchar {
    var byte: c_uchar = 0 as c_uchar;
    unsafe {
        byte = **inbuf;
        inbuf = inbuf + 1;
    }
    return byte;
}
fn decode_white_run(inbuf: ptr ptr c_uchar) -> i32 {
    var state: c_short = 0;
    var action: c_short = 0;
    var runlen: i32 = 0;
    unsafe {
        state = sp_bit;
    }
    while (true) {
        var sb: c_short = 0;
        unsafe {
            sb = sp_bit;
        }
        if (sb == (0 as c_short)) {
            unsafe {
                sp_data = fetchByte(inbuf) as c_short;
            }
        }
        var decoded: bool = false;
        while (!decoded) {
            unsafe {
                action = TIFFFax1DAction[state][sp_data] as c_short;
                state = TIFFFax1DNextState[state][sp_data] as c_short;
            }
            if (action == (0 as c_short)) {
                unsafe {
                    sp_data = fetchByte(inbuf) as c_short;
                }
            } else {
                decoded = true;
            }
        }
        if (action == (1 as c_short)) {
            return -1;
        }
        if (action == (210 as c_short)) {
            return -3;
        }
        unsafe {
            sp_bit = state;
        }
        var widx: c_short = action - (2 as c_short);
        unsafe {
            action = TIFFFaxWhiteCodes[widx].runlen;
        }
        runlen = runlen + (action as i32);
        if (action < (64 as c_short)) {
            return runlen;
        }
    }
}
