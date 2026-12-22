// main.sc: a rotating 3D box rendered with Vulkan through vulkan.sc.
//
// SAFETY: this file contains no `unsafe`, no foreign calls and no raw
// pointers. All Vulkan/GLFW calls are confined to vulkan.sc, which exposes
// the safe App API used here. This file only supplies data (cube vertices
// and indices) and computes the model-view-projection matrix.

use io = include(std/io.sc);
use meta = include(meta.sc);
use math = include(std/math.sc);
use time = include(std/time.sc);
use vk = include("vulkan.sc");

// Cube vertices: 4 per face, position (x, y, z) + color (r, g, b).
// Faces: front(+z red), back(-z green), top(+y blue),
// bottom(-y yellow), right(+x magenta), left(-x cyan).
fn cube_vertices() -> [144]f32 {
    return [
        // front
        -0.5, -0.5, 0.5, 1.0, 0.0, 0.0,  0.5, -0.5, 0.5, 1.0, 0.0, 0.0,
         0.5,  0.5, 0.5, 1.0, 0.0, 0.0, -0.5,  0.5, 0.5, 1.0, 0.0, 0.0,
        // back
         0.5, -0.5, -0.5, 0.0, 1.0, 0.0, -0.5, -0.5, -0.5, 0.0, 1.0, 0.0,
        -0.5,  0.5, -0.5, 0.0, 1.0, 0.0,  0.5,  0.5, -0.5, 0.0, 1.0, 0.0,
        // top
        -0.5,  0.5, 0.5, 0.0, 0.0, 1.0,  0.5,  0.5, 0.5, 0.0, 0.0, 1.0,
         0.5,  0.5, -0.5, 0.0, 0.0, 1.0, -0.5,  0.5, -0.5, 0.0, 0.0, 1.0,
        // bottom
        -0.5, -0.5, -0.5, 1.0, 1.0, 0.0,  0.5, -0.5, -0.5, 1.0, 1.0, 0.0,
         0.5, -0.5,  0.5, 1.0, 1.0, 0.0, -0.5, -0.5,  0.5, 1.0, 1.0, 0.0,
        // right
         0.5, -0.5,  0.5, 1.0, 0.0, 1.0,  0.5, -0.5, -0.5, 1.0, 0.0, 1.0,
         0.5,  0.5, -0.5, 1.0, 0.0, 1.0,  0.5,  0.5,  0.5, 1.0, 0.0, 1.0,
        // left
        -0.5, -0.5, -0.5, 0.0, 1.0, 1.0, -0.5, -0.5,  0.5, 0.0, 1.0, 1.0,
        -0.5,  0.5,  0.5, 0.0, 1.0, 1.0, -0.5,  0.5, -0.5, 0.0, 1.0, 1.0,
    ];
}

fn cube_indices() -> [36]u32 {
    return [
        0, 1, 2, 0, 2, 3,      // front
        4, 5, 6, 4, 6, 7,      // back
        8, 9, 10, 8, 10, 11,   // top
        12, 13, 14, 12, 14, 15, // bottom
        16, 17, 18, 16, 18, 19, // right
        20, 21, 22, 20, 22, 23, // left
    ];
}

// Column-major 4x4 matrix multiplication: out = a * b.
fn mul(a: [16]f32, b: [16]f32) -> [16]f32 {
    var out: [16]f32;
    var col: usize = 0;
    while col < 4 {
        var row: usize = 0;
        while row < 4 {
            var sum: f32 = 0.0;
            var k: usize = 0;
            while k < 4 {
                sum = sum + a[k * 4 + row] * b[col * 4 + k];
                k = k + 1;
            }
            out[col * 4 + row] = sum;
            row = row + 1;
        }
        col = col + 1;
    }
    return out;
}

fn identity() -> [16]f32 {
    return [1.0, 0.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 0.0, 1.0];
}

// Vulkan clip space: Y and Z are flipped relative to OpenGL.
fn perspective(fovy: f32, aspect: f32, near: f32, far: f32) -> [16]f32 {
    const f: f32 = 1.0 / math.tanf(fovy / 2.0);
    var m: [16]f32;
    var i: usize = 0;
    while i < 16 { m[i] = 0.0; i = i + 1; }
    m[0] = f / aspect;
    m[5] = -f;
    m[10] = (far + near) / (near - far);
    m[11] = -1.0;
    m[14] = (2.0 * far * near) / (near - far);
    return m;
}

fn rotate_x(angle: f32) -> [16]f32 {
    const c: f32 = math.cosf(angle);
    const s: f32 = math.sinf(angle);
    return [1.0, 0.0, 0.0, 0.0, 0.0, c, s, 0.0, 0.0, -s, c, 0.0, 0.0, 0.0, 0.0, 1.0];
}

fn rotate_y(angle: f32) -> [16]f32 {
    const c: f32 = math.cosf(angle);
    const s: f32 = math.sinf(angle);
    return [c, 0.0, -s, 0.0, 0.0, 1.0, 0.0, 0.0, s, 0.0, c, 0.0, 0.0, 0.0, 0.0, 1.0];
}

fn translate(z: f32) -> [16]f32 {
    return [1.0, 0.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, z, 1.0];
}

// Shader SPIR-V is embedded at compile time; build.sh compiles the GLSL first.
const VERT_SPV: []u8 = meta.embed("shaders/vert.spv");
const FRAG_SPV: []u8 = meta.embed("shaders/frag.spv");

fn main() -> i32 {
    const vertices: [144]f32 = cube_vertices();
    const indices: [36]u32 = cube_indices();
    var app: vk.App = match vk.App.create(VERT_SPV, FRAG_SPV, vertices[0..144], indices[0..36]) {
        Ok(v) => { v }
        Err(e) => {
            io.eprintln("3dbox: failed to create Vulkan app:", e.code as i32, e.message());
            return 1;
        }
    };
    io.println("3dbox: window open, rotating box. Close the window to exit.");
    // Rotation is time-based (radians per second), not per-frame, so it looks
    // the same at any frame rate.
    const t0: time.Instant = time.Instant.now();
    const spin_rad_per_sec: f32 = 0.8;
    while !app.should_close() {
        vk.poll_events();
        const elapsed: time.Duration = t0.elapsed();
        const elapsed_ns: u64 = elapsed.as_nanos();
        const secs: f32 = (elapsed_ns as f32) / 1000000000.0;
        const angle: f32 = secs * spin_rad_per_sec;
        const model: [16]f32 = mul(translate(-3.0), mul(rotate_y(angle), rotate_x(angle * 0.6)));
        const proj: [16]f32 = perspective(0.7853982, 800.0 / 600.0, 0.1, 10.0);
        const mvp: [16]f32 = mul(proj, model);
        match app.frame(mvp) {
            Ok(_) => { }
            Err(e) => {
                io.eprintln("3dbox: frame failed:", e.code as i32, e.message());
                return 1;
            }
        }
    }
    return 0;
}
