// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20071114-1.c
// tags: portable c99
// c-note: uint8/uint16/uint32/bool8 typedefs are spelled c_uchar/
// c-note: c_ushort/c_uint/c_uchar directly. APU and IAPU are var
// c-note: globals; every field read/write and RAM indexing through
// c-note: them is inside unsafe, sequenced through locals where a
// c-note: value is needed in a condition or call argument. Address is
// c-note: a var parameter (masked in place). Hex constants are spelled
// c-note: decimal. In ApuCA the *(uint16 *)(PC+1) load, the >>13 bit
// c-note: extract and the carry test are read inside unsafe first.
struct SIAPU {
    PC: ptr c_uchar,
    RAM: ptr c_uchar,
    Bit: c_uchar,
    Address: c_uint,
    WaitAddress1: ptr c_uchar,
    WaitAddress2: ptr c_uchar,
    _Carry: c_uchar
}
struct SAPU {
    ShowROM: c_uchar,
    OutPorts: [4]c_uchar,
    ExtraRAM: [64]c_uchar,
    TimerTarget: [3]c_ushort
}
var APU: SAPU = SAPU { ShowROM: 0, OutPorts: [0, ..], ExtraRAM: [0, ..], TimerTarget: [0, ..] };
var IAPU: SIAPU = SIAPU { PC: null, RAM: null, Bit: 0, Address: 0, WaitAddress1: null, WaitAddress2: null, _Carry: 0 };
extern "C" {
    fn S9xSetAPUControl(byte: c_uchar) -> void;
    fn S9xSetAPUDSP(byte: c_uchar) -> void;
    fn S9xGetAPUDSP() -> c_uchar;
}
fn S9xAPUGetByte(var Address: c_uint) -> c_uchar {
    var t: c_uchar = 0;
    var r: c_uchar = 0;
    Address = Address & 65535;
    if ((Address <= 255) && (Address >= 240)) {
        if ((Address >= 244) && (Address <= 247)) {
            unsafe {
                IAPU.WaitAddress2 = IAPU.WaitAddress1;
                IAPU.WaitAddress1 = IAPU.PC;
                r = IAPU.RAM[Address as usize];
            }
            return r;
        } else if (Address == 243) {
            return S9xGetAPUDSP();
        }
        if (Address >= 253) {
            unsafe {
                IAPU.WaitAddress2 = IAPU.WaitAddress1;
                IAPU.WaitAddress1 = IAPU.PC;
                t = IAPU.RAM[Address as usize];
                IAPU.RAM[Address as usize] = 0;
            }
            return t;
        }
        unsafe {
            r = IAPU.RAM[Address as usize];
        }
        return r;
    } else {
        unsafe {
            r = IAPU.RAM[Address as usize];
        }
        return r;
    }
}
fn S9xAPUSetByte(byte: c_uchar, var Address: c_uint) -> void {
    var show: c_uchar = 0;
    Address = Address & 65535;
    if ((Address <= 255) && (Address >= 240)) {
        if (Address == 243) {
            S9xSetAPUDSP(byte);
        } else if ((Address >= 244) && (Address <= 247)) {
            unsafe {
                APU.OutPorts[(Address - 244) as usize] = byte;
            }
        } else if (Address == 241) {
            S9xSetAPUControl(byte);
        } else if (Address < 253) {
            unsafe {
                IAPU.RAM[Address as usize] = byte;
            }
            if (Address >= 250) {
                unsafe {
                    if (byte == (0 as c_uchar)) {
                        APU.TimerTarget[(Address - 250) as usize] = 256;
                    } else {
                        APU.TimerTarget[(Address - 250) as usize] = byte as c_ushort;
                    }
                }
            }
        }
    } else {
        if (Address < 65472) {
            unsafe {
                IAPU.RAM[Address as usize] = byte;
            }
        } else {
            unsafe {
                APU.ExtraRAM[(Address - 65472) as usize] = byte;
                show = APU.ShowROM;
            }
            if (show == (0 as c_uchar)) {
                unsafe {
                    IAPU.RAM[Address as usize] = byte;
                }
            }
        }
    }
}
fn ApuCA() -> void {
    var addr: c_uint = 0;
    var bit: c_uchar = 0;
    var carry: c_uchar = 0;
    var r1: c_uchar = 0;
    var sh: c_uint = 0;
    unsafe {
        IAPU.Address = (*((IAPU.PC + 1) as ptr c_ushort)) as c_uint;
        addr = IAPU.Address;
        bit = (IAPU.Address >> 13) as c_uchar;
        carry = IAPU._Carry;
    }
    if (carry != (0 as c_uchar)) {
        r1 = S9xAPUGetByte(addr);
        sh = (1 as c_uint) << (bit as c_uint);
        S9xAPUSetByte(((r1 as c_uint) | sh) as c_uchar, addr);
    } else {
        r1 = S9xAPUGetByte(addr);
        sh = (1 as c_uint) << (bit as c_uint);
        S9xAPUSetByte(((r1 as c_uint) & (~sh)) as c_uchar, addr);
    }
}
