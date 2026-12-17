// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr29201.c
// tags: portable c89
// c-note: gboolean is i32 (values are 0/1 ints). The 1-bit field
// c-note: user_has_move_resized is a plain c_uint field; only the
// c-note: assignment of 1 is observed. Forward typedefs are
// c-note: dropped (pointer fields to later types resolve); the
// c-note: meta_window_get_position prototype is dropped and the
// c-note: definition ordered first (TI-16).
// c-note: adjust_for_gravity and
// c-note: meta_window_move_resize_internal are implicit-int in C
// c-note: and fall off the end; spelled -> void. Uninitialized
// c-note: locals are zero-initialized. The switch fall-through in
// c-note: the second gravity switch repeats the tails per arm.
// c-note: window->frame conditional pointer arguments are hoisted
// c-note: into temporaries inside unsafe.
// c-note: meta_window_constrain and meta_topic_real are
// c-note: undeclared in C; declared extern "C" here.
struct MetaDisplay {
}
struct MetaRectangle {
    x: i32,
    y: i32
}
struct XSizeHints {
    win_gravity: i32
}
struct MetaFrameGeometry {
}
struct MetaFrame {
    window: ptr MetaWindow,
    rect: MetaRectangle,
    child_x: i32,
    child_y: i32
}
struct MetaWindow {
    display: ptr MetaDisplay,
    frame: ptr MetaFrame,
    user_has_move_resized: c_uint,
    user_rect: MetaRectangle,
    size_hints: XSizeHints
}
enum MetaStackLayer { META_DEBUG_FOCUS = 1, META_DEBUG_WORKAREA = 2, META_DEBUG_STACK = 64, META_DEBUG_WINDOW_OPS = 128, META_DEBUG_GEOMETRY = 1048576, META_DEBUG_EDGE_RESISTANCE = 2097152 }
enum MetaMoveResizeFlags { META_IS_CONFIGURE_REQUEST = 1, META_DO_GRAVITY_ADJUST = 8, META_IS_RESIZE_ACTION = 16 }
extern "C" {
    fn meta_window_constrain(window: ptr MetaWindow, fgeom: ptr MetaFrameGeometry, flags: MetaMoveResizeFlags, resize_gravity: i32, old_rect: ptr MetaRectangle, new_rect: ptr MetaRectangle) -> void;
    fn meta_topic_real(domain: MetaStackLayer, topic: ptr const c_char) -> void;
}
fn meta_window_get_position(window: ptr MetaWindow, x: ptr i32, y: ptr i32) -> void {
    var hasframe: bool = false;
    unsafe {
        hasframe = (*window).frame != null;
    }
    if (hasframe) {
        unsafe {
            *x = (*((*window).frame)).rect.x + (*((*window).frame)).child_x;
            *y = (*((*window).frame)).rect.y + (*((*window).frame)).child_y;
        }
    }
}
fn adjust_for_gravity(window: ptr MetaWindow, fgeom: ptr MetaFrameGeometry, coords_assume_border: i32, gravity: i32, rect: ptr MetaRectangle) -> void {
    var ref_x: i32 = 0;
    var ref_y: i32 = 0;
    var child_x: i32 = 0;
    var child_y: i32 = 0;
    var frame_width: i32 = 0;
    var frame_height: i32 = 0;
    match (gravity) {
        1 => {
            unsafe {
                ref_x = (*rect).x;
            }
        }
        default => {
        }
    }
    match (gravity) {
        1 => {
            unsafe {
                (*rect).y = ref_y + child_y;
                (*rect).x = ref_x - (frame_width / 2) + child_x;
            }
        }
        2 => {
            unsafe {
                (*rect).x = ref_x - (frame_width / 2) + child_x;
            }
        }
        3 | 5 | 6 => {
            unsafe {
                (*rect).x = ref_x - frame_width + child_x;
            }
        }
        default => {
        }
    }
}
fn meta_window_move_resize_internal(window: ptr MetaWindow, flags: MetaMoveResizeFlags, resize_gravity: i32, root_x_nw: i32, root_y_nw: i32, w: i32, h: i32) -> void {
    var mask: c_uint = 0;
    var fgeom: MetaFrameGeometry = MetaFrameGeometry { };
    var need_resize_client: i32 = 0;
    var is_configure_request: i32 = 0;
    var new_rect: MetaRectangle = MetaRectangle { x: 0, y: 0 };
    var old_rect: MetaRectangle = MetaRectangle { x: 0, y: 0 };
    var fg: ptr MetaFrameGeometry = null;
    var grav: i32 = 0;
    var xp: ptr i32 = null;
    var yp: ptr i32 = null;
    unsafe {
        if ((*window).frame != null) {
            fg = (&fgeom) as ptr MetaFrameGeometry;
        }
        grav = (*window).size_hints.win_gravity;
    }
    adjust_for_gravity(window, fg, is_configure_request, grav, (&new_rect) as ptr MetaRectangle);
    meta_window_constrain(window, fg, flags, resize_gravity, (&old_rect) as ptr MetaRectangle, (&new_rect) as ptr MetaRectangle);
    if (mask != (0 as c_uint)) {
        var topic: str = "false";
        if (need_resize_client != 0) {
            topic = "true";
        }
        meta_topic_real(MetaStackLayer.META_DEBUG_GEOMETRY, topic);
    }
    unsafe {
        (*window).user_has_move_resized = (1 as c_uint);
        xp = (&((*window).user_rect.x)) as ptr i32;
        yp = (&((*window).user_rect.y)) as ptr i32;
    }
    meta_window_get_position(window, xp, yp);
}
