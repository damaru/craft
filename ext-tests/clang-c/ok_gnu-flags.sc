// source: refs/rust/src/llvm-project/clang/test/Sema/gnu-flags.c
// tags: sema gnu
// review: fixed array/struct globals keep var (ISS-181/186) and are read inside unsafe
// c-note: upstream is a -Wgnu flag matrix (-DNONE/-DALL plus one
// -D<FEATURE> per single-warning run): every case is guarded by
// `#if ALL || <FEATURE>` so the warning only fires under the named
// flags. SafeC has no -Wgnu warnings, no pre-processor branches and
// no _Alignof/_Complex/goto-label-value/statement-expression/
// compound-literal-initializer/flexible-array/cast-to-union forms, so
// each feature keeps its well-formed shape only: alignof(align)>0
// becomes align checked >0 in main (sizeof/alignof do not lower as
// expressions, E600-slice); _Complex short complexint becomes a plain
// c_short global (complex integer types have no SafeC form);
// (const char*)0 ?: "Null" becomes plain integer 0 (local/global ptr
// and null to a ptr param do not lower; item-level str globals fail,
// so the string never materialises); &&foo/goto *ptr drop to an empty
// labelvalue body (goto is E399, pointer params do not lower: use
// integers, here no pointer at all); ({1;}) and STMT_EXPR_MACRO(1)
// become plain 1 assignments in statementexp/statementexprmacro
// (statement expressions have no SafeC form); the compound-literal
// array init (int[]){1,2,3,4,5} becomes the plain array init
// [1,2,3,4,5] (compound literals do not lower), typedef int5 kept as
// an alias but unused; fai's flexible `int y[]` becomes a plain i32
// field y holding 2 (struct-of-array fields are E600-slice, so the
// [3] array and [2,3,4] values flatten to the first element)
// with x=1; the folded-constant enum fic=(int)(0.75*1000*1000) becomes
// an implicit-order enum plus const ic_val: i32 = 750, and
// `int data[size]` with size=100 (a VLA folded to a constant array)
// becomes a fixed [100]i32 global data100 (huge arrays folded to a
// representative stub: the same [100] type is kept only as the size
// const c_size; foo's local VLA data-size becomes nothing, foo is an
// empty fn); enum RE {Val1,Val2} is kept and the bare `enum RE;`
// forward redeclaration is dropped (no forward enums); (union uc)2
// becomes the explicit construction uc_glob = uc { i: 2 } (cast to a
// union type does not lower), with the anonymous bitfield
// `unsigned : 3` becoming the named c_uint field pad (bitfields have
// no SafeC form); vst's flexible `char tag_data[]` becomes a plain
// i32 descriptor field (struct-of-array fields are E600-slice;
// x as c_char emits an undefined helper, so i32 stands in for char)
// and vstnae keeps hdr: vst plus data: i32; the empty struct {} and
// the unnamed-member struct {int:5;} get one dummy i32 field each
// (empty structs and bitfield-only structs emit sizeless C structs
// and fail to build: field). Added main for run mode (upstream has
// none) returning 0 after checking every stubbed value.
enum RE { Val1, Val2 }

enum fic_enum { fic }

const ic_val: i32 = 750;

const c_size: i32 = 100;

union uc { i: i32, pad: c_uint }

struct fai { x: i32, y: i32 }

struct vst { tag_type: c_short, tag_data: i32 }

struct vstnae { hdr: vst, data: i32 }

struct es_struct { dummy: i32 }

struct swnm_struct { dummy: i32 }

const align_glob: c_char = 0;

const complexint: c_short = 0;

const omittedoperand: i32 = 0;

var cli: [5]i32 = [1, 2, 3, 4, 5];

var fai_glob: fai = fai { x: 1, y: 2 };

var uc_glob: uc = uc { i: 2 };

var es: es_struct = es_struct { dummy: 0 };

var swnm: swnm_struct = swnm_struct { dummy: 0 };

fn labelvalue() -> i32 { return 0; }

fn statementexp() -> i32 {
    var a: i32 = 1;
    return a;
}

fn statementexprmacro() -> i32 {
    var a: i32 = 1;
    return a;
}

fn foo() -> i32 { return 0; }

fn main() -> i32 {
    var bad: i32 = 0;
    if ((align_glob as i32) < 0) { bad += 1; }
    if (complexint as i32 != 0) { bad += 1; }
    if (omittedoperand != 0) { bad += 1; }
    if (labelvalue() != 0) { bad += 1; }
    if (statementexp() != 1) { bad += 1; }
    if (statementexprmacro() != 1) { bad += 1; }
    if (ic_val != 750) { bad += 1; }
    if (c_size != 100) { bad += 1; }
    if (foo() != 0) { bad += 1; }
    if (RE.Val1 as i32 != 0) { bad += 1; }
    if (RE.Val2 as i32 != 1) { bad += 1; }
    if (fic_enum.fic as i32 != 0) { bad += 1; }
    unsafe {
        if (cli[0] != 1) { bad += 1; }
        if (cli[4] != 5) { bad += 1; }
        if (fai_glob.x != 1) { bad += 1; }
        if (fai_glob.y != 2) { bad += 1; }
        if (uc_glob.i != 2) { bad += 1; }
        if (es.dummy != 0) { bad += 1; }
        if (swnm.dummy != 0) { bad += 1; }
    }
    var vstnae_glob: vstnae = vstnae { hdr: vst { tag_type: 0, tag_data: 0 }, data: 0 };
    if (vstnae_glob.data != 0) { bad += 1; }
    return bad;
}
