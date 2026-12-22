// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20090114-1.c
// tags: portable c89
// c-note: InputParameters/ImageParameters are named structs as in C.
// c-note: The extern input/img globals are given var storage (null).
// c-note: T is a var c_long global. All input->/img-> field reads and
// c-note: T writes are inside unsafe, sequenced through locals read
// c-note: once at the head (there are no intervening calls that could
// c-note: change the fields). The switch on img->type becomes a match
// c-note: on the sequenced local. The dg skip line is dropped.
// c-note: The field named type is renamed type_val (type is
// c-note: reserved).
struct InputParameters {
    MbInterlace: i32,
    channel_type: i32
}
struct ImageParameters {
    type_val: i32,
    NumberofCodedPFrame: i32,
    NumberofGOP: i32,
    NumberofPPicture: i32,
    FieldControl: i32,
    Frame_Total_Number_MB: i32,
    NumberofCodedMacroBlocks: i32,
    BasicUnit: i32
}
var input: ptr InputParameters = null;
var img: ptr ImageParameters = null;
var T: c_long = 0;
fn rc_init_pict(fieldpic: i32) -> void {
    var mb: i32 = 0;
    var cht: i32 = 0;
    var ftmb: c_long = 0;
    var ncp: i32 = 0;
    var npp: i32 = 0;
    var fc: i32 = 0;
    var itype: i32 = 0;
    unsafe {
        mb = (*input).MbInterlace;
        cht = (*input).channel_type;
        ftmb = (*img).Frame_Total_Number_MB as c_long;
        (*img).NumberofCodedMacroBlocks = 0;
        ncp = (*img).NumberofCodedPFrame;
        npp = (*img).NumberofPPicture;
        fc = (*img).FieldControl;
        itype = (*img).type_val;
    }
    if (mb != 0) {
        unsafe {
            T = ftmb;
        }
    }
    if ((cht == 1) && (ncp == 58)) {
        unsafe {
            T = 4;
        }
    }
    if (fieldpic != 0) {
        match (itype) {
            0 => {
                if ((ncp > 0) && (fc == 1)) {
                    unsafe {
                        T = 3;
                    }
                }
                if (npp == 1) {
                    unsafe {
                        T = 2;
                    }
                }
            }
            default => {
            }
        }
        if ((itype == 0) && (ncp > 0)) {
            unsafe {
                T = 0;
            }
        }
    }
    if ((itype == 0) && (fc == 1)) {
        unsafe {
            T = 1;
        }
    }
}
