// source: refs/rust/src/llvm-project/clang/test/Sema/arm-mve-immediates.c
// tags: sema arm
// review: ok
// c-note: The upstream file checks that MVE intrinsics accept only in-range,
// correctly aligned / 8-bit-form immediates; every out-of-range call has an
// expected-error. SafeC has no MVE types or intrinsics, so each vector typedef
// is an i32 alias (which also collapses the per-element-type intrinsic
// overloads to one fn per name) and each intrinsic is a stand-in fn with the
// same name and arity that computes a trivial result. The immediate arguments
// keep their literal values, so the call shapes and the out-of-range cases are
// preserved. SafeC forbids assigning to a parameter (E003), so test_simd_bic_orr
// works on mutable locals hh/ww seeded from h/w. 0xFF000000 does not fit an i32
// literal, so it is written as its two's-complement value -16777216. main is
// added for the run-mode area.
type uint32x4_t = i32;
type uint64x2_t = i32;
type uint8x16_t = i32;
type uint16x8_t = i32;
type int16x8_t = i32;
type int32x4_t = i32;
type float16x8_t = i32;
type float32x4_t = i32;

fn vldrdq_gather_base_s64(addr: uint64x2_t, off: i32) -> uint64x2_t { return addr + off; }
fn vldrwq_gather_base_s32(addr: uint32x4_t, off: i32) -> uint32x4_t { return addr + off; }

fn vstrdq_scatter_base(addr: uint64x2_t, off: i32, val: uint64x2_t) -> void { }
fn vstrwq_scatter_base(addr: uint32x4_t, off: i32, val: uint32x4_t) -> void { }

fn vgetq_lane_u8(v: uint8x16_t, lane: i32) -> i32 { return v + lane; }
fn vgetq_lane_u16(v: uint16x8_t, lane: i32) -> i32 { return v + lane; }
fn vgetq_lane_u32(v: uint32x4_t, lane: i32) -> i32 { return v + lane; }
fn vgetq_lane_u64(v: uint64x2_t, lane: i32) -> i32 { return v + lane; }

fn vsetq_lane_u8(val: i32, v: uint8x16_t, lane: i32) -> uint8x16_t { return val + v + lane; }
fn vsetq_lane_u16(val: i32, v: uint16x8_t, lane: i32) -> uint16x8_t { return val + v + lane; }
fn vsetq_lane_u32(val: i32, v: uint32x4_t, lane: i32) -> uint32x4_t { return val + v + lane; }
fn vsetq_lane_u64(val: i32, v: uint64x2_t, lane: i32) -> uint64x2_t { return val + v + lane; }

fn vshlq_n(v: i32, n: i32) -> i32 { return v + n; }
fn vqshlq_n(v: i32, n: i32) -> i32 { return v + n; }
fn vsliq(a: i32, b: i32, n: i32) -> i32 { return a + b + n; }
fn vshllbq(v: i32, n: i32) -> i32 { return v + n; }
fn vshrq(v: i32, n: i32) -> i32 { return v - n; }
fn vshrntq(a: i32, b: i32, n: i32) -> i32 { return a - b - n; }
fn vsriq(a: i32, b: i32, n: i32) -> i32 { return a + b - n; }

fn vbicq(v: i32, imm: i32) -> i32 { return v & ~imm; }
fn vorrq(v: i32, imm: i32) -> i32 { return v | imm; }
fn vmvnq_n_u16(imm: i32) -> uint16x8_t { return ~imm; }
fn vmvnq_n_u32(imm: i32) -> uint32x4_t { return ~imm; }
fn vidupq_n_u16(base: i32, step: i32) -> uint16x8_t { return base + step; }
fn vcvtq_n_f16_u16(v: uint16x8_t, n: i32) -> float16x8_t { return v + n; }
fn vcvtq_n_s32_f32(v: int32x4_t, n: i32) -> float32x4_t { return v + n; }

fn test_load_offsets(addr32: uint32x4_t, addr64: uint64x2_t) -> void {
    vldrdq_gather_base_s64(addr64, 0);
    vldrdq_gather_base_s64(addr64, 8);
    vldrdq_gather_base_s64(addr64, 2 * 8);
    vldrdq_gather_base_s64(addr64, 125 * 8);
    vldrdq_gather_base_s64(addr64, 126 * 8);
    vldrdq_gather_base_s64(addr64, 127 * 8);
    vldrdq_gather_base_s64(addr64, -125 * 8);
    vldrdq_gather_base_s64(addr64, -126 * 8);
    vldrdq_gather_base_s64(addr64, -127 * 8);
    vldrdq_gather_base_s64(addr64, 128 * 8);
    vldrdq_gather_base_s64(addr64, -128 * 8);
    vldrdq_gather_base_s64(addr64, 4);
    vldrdq_gather_base_s64(addr64, 1);

    vldrwq_gather_base_s32(addr32, 0);
    vldrwq_gather_base_s32(addr32, 4);
    vldrwq_gather_base_s32(addr32, 2 * 4);
    vldrwq_gather_base_s32(addr32, 125 * 4);
    vldrwq_gather_base_s32(addr32, 126 * 4);
    vldrwq_gather_base_s32(addr32, 127 * 4);
    vldrwq_gather_base_s32(addr32, -125 * 4);
    vldrwq_gather_base_s32(addr32, -126 * 4);
    vldrwq_gather_base_s32(addr32, -127 * 4);
    vldrwq_gather_base_s32(addr32, 128 * 4);
    vldrwq_gather_base_s32(addr32, -128 * 4);
    vldrwq_gather_base_s32(addr32, 2);
    vldrwq_gather_base_s32(addr32, 1);

    vstrdq_scatter_base(addr64, 0, addr64);
    vstrdq_scatter_base(addr64, 8, addr64);
    vstrdq_scatter_base(addr64, 2 * 8, addr64);
    vstrdq_scatter_base(addr64, 125 * 8, addr64);
    vstrdq_scatter_base(addr64, 126 * 8, addr64);
    vstrdq_scatter_base(addr64, 127 * 8, addr64);
    vstrdq_scatter_base(addr64, -125 * 8, addr64);
    vstrdq_scatter_base(addr64, -126 * 8, addr64);
    vstrdq_scatter_base(addr64, -127 * 8, addr64);
    vstrdq_scatter_base(addr64, 128 * 8, addr64);
    vstrdq_scatter_base(addr64, -128 * 8, addr64);
    vstrdq_scatter_base(addr64, 4, addr64);
    vstrdq_scatter_base(addr64, 1, addr64);

    vstrwq_scatter_base(addr32, 0, addr32);
    vstrwq_scatter_base(addr32, 4, addr32);
    vstrwq_scatter_base(addr32, 2 * 4, addr32);
    vstrwq_scatter_base(addr32, 125 * 4, addr32);
    vstrwq_scatter_base(addr32, 126 * 4, addr32);
    vstrwq_scatter_base(addr32, 127 * 4, addr32);
    vstrwq_scatter_base(addr32, -125 * 4, addr32);
    vstrwq_scatter_base(addr32, -126 * 4, addr32);
    vstrwq_scatter_base(addr32, -127 * 4, addr32);
    vstrwq_scatter_base(addr32, 128 * 4, addr32);
    vstrwq_scatter_base(addr32, -128 * 4, addr32);
    vstrwq_scatter_base(addr32, 2, addr32);
    vstrwq_scatter_base(addr32, 1, addr32);
}

fn test_lane_indices(v16: uint8x16_t, v8: uint16x8_t, v4: uint32x4_t, v2: uint64x2_t) -> void {
    vgetq_lane_u8(v16, -1);
    vgetq_lane_u8(v16, 0);
    vgetq_lane_u8(v16, 15);
    vgetq_lane_u8(v16, 16);

    vgetq_lane_u16(v8, -1);
    vgetq_lane_u16(v8, 0);
    vgetq_lane_u16(v8, 7);
    vgetq_lane_u16(v8, 8);

    vgetq_lane_u32(v4, -1);
    vgetq_lane_u32(v4, 0);
    vgetq_lane_u32(v4, 3);
    vgetq_lane_u32(v4, 4);

    vgetq_lane_u64(v2, -1);
    vgetq_lane_u64(v2, 0);
    vgetq_lane_u64(v2, 1);
    vgetq_lane_u64(v2, 2);

    vsetq_lane_u8(23, v16, -1);
    vsetq_lane_u8(23, v16, 0);
    vsetq_lane_u8(23, v16, 15);
    vsetq_lane_u8(23, v16, 16);

    vsetq_lane_u16(23, v8, -1);
    vsetq_lane_u16(23, v8, 0);
    vsetq_lane_u16(23, v8, 7);
    vsetq_lane_u16(23, v8, 8);

    vsetq_lane_u32(23, v4, -1);
    vsetq_lane_u32(23, v4, 0);
    vsetq_lane_u32(23, v4, 3);
    vsetq_lane_u32(23, v4, 4);

    vsetq_lane_u64(23, v2, -1);
    vsetq_lane_u64(23, v2, 0);
    vsetq_lane_u64(23, v2, 1);
    vsetq_lane_u64(23, v2, 2);
}

fn test_immediate_shifts(vb: uint8x16_t, vh: uint16x8_t, vw: uint32x4_t) -> void {
    vshlq_n(vb, 0);
    vshlq_n(vb, 7);
    vshlq_n(vh, 0);
    vshlq_n(vh, 15);
    vshlq_n(vw, 0);
    vshlq_n(vw, 31);
    vshlq_n(vb, -1);
    vshlq_n(vb, 8);
    vshlq_n(vh, -1);
    vshlq_n(vh, 16);
    vshlq_n(vw, -1);
    vshlq_n(vw, 32);

    vqshlq_n(vb, 0);
    vqshlq_n(vb, 7);
    vqshlq_n(vh, 0);
    vqshlq_n(vh, 15);
    vqshlq_n(vw, 0);
    vqshlq_n(vw, 31);
    vqshlq_n(vb, -1);
    vqshlq_n(vb, 8);
    vqshlq_n(vh, -1);
    vqshlq_n(vh, 16);
    vqshlq_n(vw, -1);
    vqshlq_n(vw, 32);

    vsliq(vb, vb, 0);
    vsliq(vb, vb, 7);
    vsliq(vh, vh, 0);
    vsliq(vh, vh, 15);
    vsliq(vw, vw, 0);
    vsliq(vw, vw, 31);
    vsliq(vb, vb, -1);
    vsliq(vb, vb, 8);
    vsliq(vh, vh, -1);
    vsliq(vh, vh, 16);
    vsliq(vw, vw, -1);
    vsliq(vw, vw, 32);

    vshllbq(vb, 1);
    vshllbq(vb, 8);
    vshllbq(vh, 1);
    vshllbq(vh, 16);
    vshllbq(vb, 0);
    vshllbq(vb, 9);
    vshllbq(vh, 0);
    vshllbq(vh, 17);

    vshrq(vb, 1);
    vshrq(vb, 8);
    vshrq(vh, 1);
    vshrq(vh, 16);
    vshrq(vw, 1);
    vshrq(vw, 32);
    vshrq(vb, 0);
    vshrq(vb, 9);
    vshrq(vh, 0);
    vshrq(vh, 17);
    vshrq(vw, 0);
    vshrq(vw, 33);

    vshrntq(vb, vh, 1);
    vshrntq(vb, vh, 8);
    vshrntq(vh, vw, 1);
    vshrntq(vh, vw, 16);
    vshrntq(vb, vh, 0);
    vshrntq(vb, vh, 9);
    vshrntq(vh, vw, 0);
    vshrntq(vh, vw, 17);

    vsriq(vb, vb, 1);
    vsriq(vb, vb, 8);
    vsriq(vh, vh, 1);
    vsriq(vh, vh, 16);
    vsriq(vw, vw, 1);
    vsriq(vw, vw, 32);
    vsriq(vb, vb, 0);
    vsriq(vb, vb, 9);
    vsriq(vh, vh, 0);
    vsriq(vh, vh, 17);
    vsriq(vw, vw, 0);
    vsriq(vw, vw, 33);
}

fn test_simd_bic_orr(h: int16x8_t, w: int32x4_t) -> void {
    var hh: int16x8_t = h;
    var ww: int32x4_t = w;
    hh = vbicq(hh, 0x0000);
    hh = vbicq(hh, 0x0001);
    hh = vbicq(hh, 0x00FF);
    hh = vbicq(hh, 0x0100);
    hh = vbicq(hh, 0x0101);
    hh = vbicq(hh, 0x01FF);
    hh = vbicq(hh, 0xFF00);

    ww = vbicq(ww, 0x00000000);
    ww = vbicq(ww, 0x00000001);
    ww = vbicq(ww, 0x000000FF);
    ww = vbicq(ww, 0x00000100);
    ww = vbicq(ww, 0x0000FF00);
    ww = vbicq(ww, 0x00010000);
    ww = vbicq(ww, 0x00FF0000);
    ww = vbicq(ww, 0x01000000);
    ww = vbicq(ww, -16777216);
    ww = vbicq(ww, 0x01000001);
    ww = vbicq(ww, 0x01FFFFFF);

    hh = vorrq(hh, 0x0000);
    hh = vorrq(hh, 0x0001);
    hh = vorrq(hh, 0x00FF);
    hh = vorrq(hh, 0x0100);
    hh = vorrq(hh, 0x0101);
    hh = vorrq(hh, 0x01FF);
    hh = vorrq(hh, 0xFF00);

    ww = vorrq(ww, 0x00000000);
    ww = vorrq(ww, 0x00000001);
    ww = vorrq(ww, 0x000000FF);
    ww = vorrq(ww, 0x00000100);
    ww = vorrq(ww, 0x0000FF00);
    ww = vorrq(ww, 0x00010000);
    ww = vorrq(ww, 0x00FF0000);
    ww = vorrq(ww, 0x01000000);
    ww = vorrq(ww, -16777216);
    ww = vorrq(ww, 0x01000001);
    ww = vorrq(ww, 0x01FFFFFF);
}

fn test_simd_vmvn() -> void {
    var h: uint16x8_t = 0;
    h = vmvnq_n_u16(0x0000);
    h = vmvnq_n_u16(0x0001);
    h = vmvnq_n_u16(0x00FF);
    h = vmvnq_n_u16(0x0100);
    h = vmvnq_n_u16(0x0101);
    h = vmvnq_n_u16(0x01FF);
    h = vmvnq_n_u16(0xFF00);

    var w: uint32x4_t = 0;
    w = vmvnq_n_u32(0x00000000);
    w = vmvnq_n_u32(0x00000001);
    w = vmvnq_n_u32(0x000000FF);
    w = vmvnq_n_u32(0x00000100);
    w = vmvnq_n_u32(0x0000FF00);
    w = vmvnq_n_u32(0x00010000);
    w = vmvnq_n_u32(0x00FF0000);
    w = vmvnq_n_u32(0x01000000);
    w = vmvnq_n_u32(-16777216);
    w = vmvnq_n_u32(0x01000001);
    w = vmvnq_n_u32(0x01FFFFFF);
    w = vmvnq_n_u32(0x0001FFFF);
    w = vmvnq_n_u32(0x000001FF);
}

fn test_vidup() -> void {
    vidupq_n_u16(0x12345678, 1);
    vidupq_n_u16(0x12345678, 2);
    vidupq_n_u16(0x12345678, 4);
    vidupq_n_u16(0x12345678, 8);
    vidupq_n_u16(0x12345678, 0);
    vidupq_n_u16(0x12345678, 16);
    vidupq_n_u16(0x12345678, -1);
    vidupq_n_u16(0x12345678, -2);
    vidupq_n_u16(0x12345678, -4);
    vidupq_n_u16(0x12345678, -8);
    vidupq_n_u16(0x12345678, 3);
    vidupq_n_u16(0x12345678, 7);
}

fn test_vcvtq() -> void {
    var vec_u16: uint16x8_t = 0;
    var vec_f16: float16x8_t = 0;
    vec_f16 = vcvtq_n_f16_u16(vec_u16, 0);
    vec_f16 = vcvtq_n_f16_u16(vec_u16, 1);
    vec_f16 = vcvtq_n_f16_u16(vec_u16, 16);
    vec_f16 = vcvtq_n_f16_u16(vec_u16, 17);

    var vec_s32: int32x4_t = 0;
    var vec_f32: float32x4_t = 0;
    vec_f32 = vcvtq_n_s32_f32(vec_s32, -1);
    vec_f32 = vcvtq_n_s32_f32(vec_s32, 1);
    vec_f32 = vcvtq_n_s32_f32(vec_s32, 32);
    vec_f32 = vcvtq_n_s32_f32(vec_s32, 33);
}

fn main() -> i32 {
    test_load_offsets(0, 0);
    test_lane_indices(0, 0, 0, 0);
    test_immediate_shifts(0, 0, 0);
    test_simd_bic_orr(0, 0);
    test_simd_vmvn();
    test_vidup();
    test_vcvtq();
    return 0;
}
