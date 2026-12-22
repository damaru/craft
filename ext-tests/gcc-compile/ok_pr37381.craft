// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr37381.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __u32 folds to c_uint and XID/Window to c_ulong. The
// c-note: sizeof ternary in the ioctl request is compile-time true
// c-note: (sizeof(int)==sizeof(int[1]) and 4<16384), so the request
// c-note: is the folded constant and __invalid_size_argument_for_IOC
// c-note: is dropped. Implicit-int DoFullScreen and the implicitly
// c-note: declared X/ioctl calls get explicit extern declarations.
// c-note: _XPrivDisplay is kept as an alias for ptr _XDisplay.
// c-note: Global reads/writes go through temps inside unsafe.
struct video_window {
    x: c_uint,
    y: c_uint,
    width: c_uint,
    height: c_uint,
}
struct _XExtData {
    root: c_ulong,
}
type Window = c_ulong;
type Screen = _XExtData;
struct _XDisplay {
    default_screen: i32,
    screens: ptr Screen,
}
type _XPrivDisplay = ptr _XDisplay;
struct XWindowAttributes {
    border_width: i32,
}
struct XSizeHints {
    x: i32,
    y: i32,
}
struct XF86VidModeModeInfo {
    hdisplay: c_ushort,
    vdisplay: c_ushort,
}
var display: ptr _XDisplay = null;
var tfd: i32 = 0;
var ccapt: i32 = 0;
var tml: i32 = 0;
var fswidth: i32 = 0;
var fsheight: i32 = 0;
var fmwin: Window = 0;
var modelines: ptr ptr XF86VidModeModeInfo = null;
var fullscreenmode: ptr XF86VidModeModeInfo = null;
var vswin: video_window = video_window {};
extern "C" {
    fn ioctl(fd: i32, req: c_ulong, arg: ptr i32) -> i32;
    fn perror(s: ptr const c_char) -> void;
    fn XTranslateCoordinates(disp: ptr _XDisplay, w: Window, destx: Window, x: i32, y: i32, dest_x: ptr i32, dest_y: ptr i32, child: ptr Window) -> i32;
    fn XF86VidModeGetAllModeLines(disp: ptr _XDisplay, screen: i32, ptml: ptr i32, pmod: ptr ptr XF86VidModeModeInfo) -> i32;
    fn XDefaultScreen(disp: ptr _XDisplay) -> i32;
    fn XF86VidModeSetViewPort(disp: ptr _XDisplay, screen: i32, x: i32, y: i32) -> i32;
}
fn DoFullScreen() -> i32 {
    var i: i32 = 0;
    var rx: i32 = 0;
    var ry: i32 = 0;
    var junkwin: Window = 0;
    var fmsizehints: XSizeHints = XSizeHints {};
    var fmwinattr: XWindowAttributes = XWindowAttributes {};
    var tfd_l: i32 = 0;
    var ccapt_l: i32 = 0;
    var fsw_l: i32 = 0;
    var fsh_l: i32 = 0;
    var disp_l: ptr _XDisplay = null;
    var fmwin_l: Window = 0;
    var bw: i32 = 0;
    unsafe {
        tfd_l = tfd;
        ccapt_l = ccapt;
        fsw_l = fswidth;
        fsh_l = fsheight;
        disp_l = display;
        fmwin_l = fmwin;
        bw = fmwinattr.border_width;
    }
    var req: i32 = ((1 << 30) | (118 << 8) | (8 << 0) | (4 << 16));
    if (ioctl(tfd_l, req as c_ulong, (&ccapt_l) as ptr i32) < 0) {
        perror("ioctl VIDIOCCAPTURE");
    }
    var rootv: Window = 0;
    var pd: _XPrivDisplay = null;
    unsafe {
        pd = disp_l as _XPrivDisplay;
        var scr: ptr Screen = (*pd).screens;
        var didx: i32 = (*pd).default_screen;
        rootv = (*(scr + (didx as usize))).root;
    }
    if (XTranslateCoordinates(disp_l, fmwin_l, rootv, 0 - bw, 0 - bw, (&rx) as ptr i32, (&ry) as ptr i32, (&junkwin) as ptr Window) == 0) {
    }
    unsafe {
        vswin.width = fsw_l as c_uint;
        vswin.height = fsh_l as c_uint;
        vswin.x = (fmsizehints.x + rx) as c_uint;
        vswin.y = (fmsizehints.y + ry) as c_uint;
    }
    if (ioctl(tfd_l, req as c_ulong, (&ccapt_l) as ptr i32) < 0) {
        var tml_l: i32 = 0;
        var mod_l: ptr ptr XF86VidModeModeInfo = null;
        XF86VidModeGetAllModeLines(disp_l, XDefaultScreen(disp_l), (&tml_l) as ptr i32, (&mod_l) as ptr ptr XF86VidModeModeInfo);
        var hit: ptr XF86VidModeModeInfo = null;
        unsafe {
            hit = mod_l[i as usize];
            modelines = mod_l;
            tml = tml_l;
        }
        var hd: c_ushort = 0;
        var vd: c_ushort = 0;
        if (hit != null) {
            unsafe {
                hd = (*hit).hdisplay;
                vd = (*hit).vdisplay;
            }
            if (((hd as i32) == fsw_l) && ((vd as i32) == fsh_l)) {
                unsafe { fullscreenmode = hit; }
            }
        }
        var vx: c_uint = 0;
        var vy: c_uint = 0;
        unsafe {
            vx = vswin.x;
            vy = vswin.y;
        }
        XF86VidModeSetViewPort(disp_l, XDefaultScreen(disp_l), vx as i32, vy as i32);
    }
    return 0;
}
