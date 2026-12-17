// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20030714-1.c
// tags: portable c99 needs-libc gcc-ext
// c-note: typedef _Bool bool and the const bool false/true aliases are
// c-note: dropped in favour of SafeC bool and literals; typedef'd enum/struct
// c-note: names become SafeC type names; bit-fields become plain fields
// c-note: (layout is not measured); anonymous struct/union members are named
// c-note: RenderFlags and FieldsUnion/u; all pointer field accesses, union
// c-note: reads and global accesses are inside unsafe; switch becomes match.
enum EPosition { STATIC, RELATIVE, ABSOLUTE, FIXED }
enum EFloat { FNONE = 0, FLEFT, FRIGHT }
struct RenderBox {
    unused: [6]i32,
    m_verticalPosition: c_short,
    m_layouted: bool,
    m_unused: bool,
    m_minMaxKnown: bool,
    m_floating: bool,
    m_positioned: bool,
    m_overhangingContents: bool,
    m_relPositioned: bool,
    m_paintSpecial: bool,
    m_isAnonymous: bool,
    m_recalcMinMax: bool,
    m_isText: bool,
    m_inline: bool,
    m_replaced: bool,
    m_mouseInside: bool,
    m_hasFirstLine: bool,
    m_isSelectionBorder: bool,
    isTableCell: (ptr RenderBox) -> bool,
}
struct RenderFlags {
    _display: c_uint,
    _bg_repeat: c_uint,
    _bg_attachment: bool,
    _overflow: c_uint,
    _vertical_align: c_uint,
    _clear: c_uint,
    _position: EPosition,
    _floating: EFloat,
    _table_layout: c_uint,
    _flowAroundFloats: bool,
    _styleType: c_uint,
    _hasHover: bool,
    _hasActive: bool,
    _clipSpecified: bool,
    _unicodeBidi: c_uint,
    _unused: i32,
}
union FieldsUnion {
    f: RenderFlags,
    _niflags: i32,
}
struct NonInheritedFlags {
    u: FieldsUnion,
}
struct RenderStyle {
    noninherited_flags: NonInheritedFlags,
}
var g_this: RenderBox = RenderBox {
    unused: [0, 0, 0, 0, 0, 0],
    m_verticalPosition: 0,
    m_layouted: false,
    m_unused: false,
    m_minMaxKnown: false,
    m_floating: false,
    m_positioned: false,
    m_overhangingContents: false,
    m_relPositioned: false,
    m_paintSpecial: false,
    m_isAnonymous: false,
    m_recalcMinMax: false,
    m_isText: false,
    m_inline: false,
    m_replaced: false,
    m_mouseInside: false,
    m_hasFirstLine: false,
    m_isSelectionBorder: false,
    isTableCell: RenderBox_isTableCell,
};
var g__style: RenderStyle = RenderStyle {
    noninherited_flags: NonInheritedFlags {
        u: FieldsUnion {
            f: RenderFlags {
                _display: 0,
                _bg_repeat: 0,
                _bg_attachment: false,
                _overflow: 0,
                _vertical_align: 0,
                _clear: 0,
                _position: EPosition.STATIC,
                _floating: EFloat.FNONE,
                _table_layout: 0,
                _flowAroundFloats: false,
                _styleType: 0,
                _hasHover: false,
                _hasActive: false,
                _clipSpecified: false,
                _unicodeBidi: 0,
                _unused: 0,
            },
        },
    },
};
extern "C" {
    fn abort() diverges;
    fn exit(status: c_int) -> void;
}
fn RenderBox_setStyle(thisin: ptr RenderBox, _style: ptr RenderStyle) -> void {
    unsafe {
        var self: ptr RenderBox = thisin;
        var oldpos: bool = false;
        var tmp: bool = (*self).m_positioned;
        oldpos = tmp;
        RenderObject_setStyle(self, _style);
        var tmppo: EPosition = (*_style).noninherited_flags.u.f._position;
        match (tmppo) {
            EPosition.ABSOLUTE | EPosition.FIXED => {
                var ltrue1: bool = true;
                (*self).m_positioned = ltrue1;
            }
            default => {
                var tmpf: EFloat = EFloat.FNONE;
                var tmpp: EPosition = EPosition.STATIC;
                if (oldpos) {
                    var ltrue2: bool = true;
                    (*self).m_positioned = ltrue2;
                    removeFromSpecialObjects(self);
                }
                {
                    var lfalse1: bool = false;
                    (*self).m_positioned = lfalse1;
                }
                tmpf = (*_style).noninherited_flags.u.f._floating;
                if (!((*self).isTableCell)(self) && !(tmpf == EFloat.FNONE)) {
                    var ltrue3: bool = true;
                    (*self).m_floating = ltrue3;
                } else {
                    tmpp = (*_style).noninherited_flags.u.f._position;
                    if (tmpp == EPosition.RELATIVE) {
                        var ltrue4: bool = true;
                        (*self).m_relPositioned = ltrue4;
                    }
                }
            }
        }
    }
}
fn RenderObject_setStyle(thisin: ptr RenderBox, style: ptr RenderStyle) -> void {
}
fn removeFromSpecialObjects(thisin: ptr RenderBox) -> void {
}
fn RenderBox_isTableCell(thisin: ptr RenderBox) -> bool {
    return false;
}
fn main() -> i32 {
    unsafe {
        g_this.m_relPositioned = false;
        g_this.m_positioned = false;
        g_this.m_floating = false;
        g_this.isTableCell = RenderBox_isTableCell;
        g__style.noninherited_flags.u.f._position = EPosition.FIXED;
        g__style.noninherited_flags.u.f._floating = EFloat.FNONE;
        RenderBox_setStyle((&g_this) as ptr RenderBox, (&g__style) as ptr RenderStyle);
        if (g_this.m_positioned != true) {
            abort();
        }
        if (g_this.m_relPositioned != false) {
            abort();
        }
        if (g_this.m_floating != false) {
            abort();
        }
        exit(0);
        return 0;
    }
}
