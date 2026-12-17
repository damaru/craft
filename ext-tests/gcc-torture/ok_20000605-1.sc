// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20000605-1.c
// tags: portable c89 needs-libc
// c-note: typedef RenderInfo uses the same name for the struct tag; locals
// c-note: y/ye/errv/step are initialized 0; info field accesses and writes
// c-note: in render_image_rgb_a are inside unsafe; int/float conversions use
// c-note: as i32 / as f32; local error is renamed errv (it shadows a
// c-note: prelude declaration); the for loop becomes a while loop over y.
struct RenderInfo { y: i32, scaley: f32, src_y: i32 }
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn bar() -> void {
}
fn render_image_rgb_a(info: ptr RenderInfo) -> i32 {
    var y: i32 = 0;
    var ye: i32 = 0;
    var errv: f32 = 0.0;
    var step: f32 = 0.0;
    unsafe {
        y = (*info).y;
        ye = 256;
        step = 1.0 / (*info).scaley;
        errv = (y as f32) * step;
        errv -= ((errv as i32) as f32) - step;
        while (y < ye) {
            if (errv >= 1.0) {
                (*info).src_y += (errv as i32);
                errv -= (errv as i32) as f32;
                bar();
            }
            errv += step;
            y += 1;
        }
        return (*info).src_y;
    }
}
fn main() -> i32 {
    var info: RenderInfo = RenderInfo { y: 0, scaley: 1.0, src_y: 0 };
    info.y = 0;
    info.src_y = 0;
    info.scaley = 1.0;
    if (render_image_rgb_a((&info) as ptr RenderInfo) != 256) {
        abort();
    }
    exit(0);
    return 0;
}
