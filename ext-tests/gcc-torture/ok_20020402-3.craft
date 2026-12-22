// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20020402-3.c
// tags: portable c89
// c-note: struct tags become types Symtab/Sec/Symbol/Block/Blockvector;
// c-note: pointer field access and indexing are inside unsafe; return 0 of
// c-note: the pointer function becomes return null; arrays of one symbol
// c-note: are initialised explicitly.
struct Symtab { blockvector: ptr Blockvector }
struct Sec { unused: ptr void }
struct Symbol { len: i32, name: ptr c_char }
struct Block {
    startaddr: c_ulonglong,
    endaddr: c_ulonglong,
    function: ptr Symbol,
    superblock: ptr Block,
    gcc_compile_flag: c_uchar,
    nsyms: i32,
    syms: [1]Symbol,
}
struct Blockvector { nblocks: i32, block: [2]ptr Block }
fn blockvector_for_pc_sect(pc: c_ulonglong, symtab: ptr Symtab) -> ptr Blockvector {
    var b: ptr Block = null;
    var bot: i32 = 0;
    var top: i32 = 0;
    var half: i32 = 0;
    var bl: ptr Blockvector = null;
    unsafe {
        bl = (*symtab).blockvector;
        b = (*bl).block[0];
        bot = 0;
        top = (*bl).nblocks;
        while (top - bot > 1) {
            half = (top - bot + 1) >> 1;
            b = (*bl).block[bot + half];
            if ((*b).startaddr <= pc) {
                bot += half;
            } else {
                top = bot + half;
            }
        }
        while (bot >= 0) {
            b = (*bl).block[bot];
            if ((*b).endaddr > pc) {
                return bl;
            }
            bot -= 1;
        }
        return null;
    }
}
fn main() -> i32 {
    var a: Block = Block {
        startaddr: 0 as c_ulonglong,
        endaddr: 0x10000 as c_ulonglong,
        function: null,
        superblock: null,
        gcc_compile_flag: 1 as c_uchar,
        nsyms: 20,
        syms: [Symbol { len: 0, name: null }],
    };
    var b: Block = Block {
        startaddr: 0x10000 as c_ulonglong,
        endaddr: 0x20000 as c_ulonglong,
        function: null,
        superblock: null,
        gcc_compile_flag: 1 as c_uchar,
        nsyms: 20,
        syms: [Symbol { len: 0, name: null }],
    };
    var bv: Blockvector = Blockvector { nblocks: 2, block: [(&a) as ptr Block, (&b) as ptr Block] };
    var s: Symtab = Symtab { blockvector: (&bv) as ptr Blockvector };
    var ret: ptr Blockvector = null;
    ret = blockvector_for_pc_sect(0x500 as c_ulonglong, (&s) as ptr Symtab);
    return 0;
}
