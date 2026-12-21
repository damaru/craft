// llm.sc: GPT-2 inference in 100% safe SafeC, ported from karpathy/llm.c
// (refs/llm.c/train_gpt2.c).  This file contains no `unsafe`, no `cinclude`,
// no raw pointers and no foreign declarations: all C interaction goes through
// the safe stdlib (std/fs, std/rw, std/io, std/vec, std/math, std/num,
// std/os, std/str).
//
// Scope: the reference forward pass (encoder, layernorm, tiled matmul, causal
// multi-head attention, GELU MLP, final layernorm, logits, softmax,
// cross-entropy), GPT-2 tokenizer decoding, and autoregressive sampling from
// the fp32 checkpoint (gpt2_124M.bin, model version 3).  Generation uses a
// KV cache (one new token position per step) and the same xorshift RNG and
// sampler as refs/llm.c/train_gpt2.c.
//
// Storage uses std/vec owned buffers with slice range views (`v[..]`,
// `^v[..]`) for the compute kernels, and ASCII/UTF-8 decoding through
// std/str.  No manual Arena sizing or lifetimes are needed.
//
// Build (release enables -O2 by default):
//   compiler/build/safec build --target linux-x86_64 --release \
//       --build-dir /tmp/llm-build examples/llm/llm.sc -o llm
//
//
// Run:
//   llm generate [--no-kv-cache] <gpt2_124M.bin> <gpt2_tokenizer.bin> [num_tokens] [seed]
//       Autoregressively sample `num_tokens` (default 16) tokens from
//       <|endoftext|> and print them (default seed 1337, as llm.c).  By default
//       generation uses a KV cache; --no-kv-cache recomputes the full sequence
//       each token, matching refs/llm.c/train_gpt2.c's reference sampler.
//   llm check <gpt2_124M.bin> <gpt2_124M_debug_state.bin>
//       Run the forward pass with the B,T,inputs,targets from the llm.c debug
//       state and compare logits and loss against the PyTorch reference.
//
// The debug state comparison uses the same tolerance as refs/llm.c/test_gpt2.c
// (1e-2 absolute) and the same deterministic sampler / RNG as train_gpt2.c.

use fs = include(std/fs.sc);
use io = include(std/io.sc);
use math = include(std/math.sc);
use num = include(std/num.sc);
use os = include(std/os.sc);
use rw = include(std/rw.sc);
use text = include(std/str.sc);
use vlib = include(std/vec.sc);

// ----------------------------------------------------------------------------
// Model configuration and storage

struct GPT2Config {
    max_seq_len: usize,
    vocab_size: usize,
    padded_vocab_size: usize,
    num_layers: usize,
    num_heads: usize,
    channels: usize,
}

// All parameter tensors are owned Vec buffers; kernels take slice views.
struct Params {
    wte: vlib.Vec(f32),       // (Vp, C)
    wpe: vlib.Vec(f32),       // (maxT, C)
    ln1w: vlib.Vec(f32),      // (L, C)
    ln1b: vlib.Vec(f32),      // (L, C)
    qkvw: vlib.Vec(f32),      // (L, 3C, C)
    qkvb: vlib.Vec(f32),      // (L, 3C)
    attprojw: vlib.Vec(f32),  // (L, C, C)
    attprojb: vlib.Vec(f32),  // (L, C)
    ln2w: vlib.Vec(f32),      // (L, C)
    ln2b: vlib.Vec(f32),      // (L, C)
    fcw: vlib.Vec(f32),       // (L, 4C, C)
    fcb: vlib.Vec(f32),       // (L, 4C)
    fcprojw: vlib.Vec(f32),   // (L, C, 4C)
    fcprojb: vlib.Vec(f32),   // (L, C)
    lnfw: vlib.Vec(f32),      // (C)
    lnfb: vlib.Vec(f32),      // (C)
}

struct Model {
    cfg: GPT2Config,
    p: Params,
}

// One layer's worth of activation buffers, reused across layers (inference
// needs no backward-pass caches).
struct Act {
    encoded: vlib.Vec(f32),    // (B,T,C)
    residual_a: vlib.Vec(f32), // (B,T,C)
    residual_b: vlib.Vec(f32), // (B,T,C)
    ln: vlib.Vec(f32),         // (B,T,C)
    qkv: vlib.Vec(f32),        // (B,T,3C)
    atty: vlib.Vec(f32),       // (B,T,C)
    att: vlib.Vec(f32),        // (B,NH,T,T)
    attproj: vlib.Vec(f32),    // (B,T,C)
    fch: vlib.Vec(f32),        // (B,T,4C)
    fch_gelu: vlib.Vec(f32),   // (B,T,4C)
    fcproj: vlib.Vec(f32),     // (B,T,C)
    logits: vlib.Vec(f32),     // (B,T,Vp)
    probs: vlib.Vec(f32),      // (B,T,Vp)
}

// Single-token decode scratch: a KV cache plus per-token vectors.
struct Decode {
    kv_cache: vlib.Vec(f32),     // (L, T_max, 2, C): K then V
    hidden: vlib.Vec(f32),       // (C)
    ln_buf: vlib.Vec(f32),       // (C)
    qkv_buf: vlib.Vec(f32),      // (3C)
    atty_buf: vlib.Vec(f32),     // (C)
    attproj_buf: vlib.Vec(f32),  // (C)
    fch_buf: vlib.Vec(f32),      // (4C)
    gelu_buf: vlib.Vec(f32),     // (4C)
    fcproj_buf: vlib.Vec(f32),   // (C)
    scores: vlib.Vec(f32),       // (T_max)
    logits: vlib.Vec(f32),       // (Vp)
    probs: vlib.Vec(f32),        // (Vp)
}

struct Tokenizer {
    offsets: vlib.Vec(usize),
    lens: vlib.Vec(u8),
    bytes: vlib.Vec(u8),
    vocab_size: usize,
    eot_token: u32,
}

// xorshift64* state, identical to random_u32() in refs/llm.c/train_gpt2.c.
struct Rng {
    state: u64,
}

fn Rng.new(seed: u64) -> Rng {
    return Rng { state: seed };
}

fn Rng.next_u32(self: ^Rng) -> u32 {
    var x: u64 = self.state;
    x = x ^ (x >> 12);
    x = x ^ (x << 25);
    x = x ^ (x >> 27);
    self.state = x;
    const mult: u64 = 0x2545F4914F6CDD1D;
    return ((x * mult) >> 32) as u32;
}

fn Rng.next_f32(self: ^Rng) -> f32 {
    return ((self.next_u32() >> 8) as f32) / 16777216.0;
}

// ----------------------------------------------------------------------------
// Checked binary reading (little-endian checkpoint files)

fn read_u32le(buf: []u8, off: usize) -> u32 {
    const b0: u32 = buf[off] as u32;
    const b1: u32 = buf[off + 1] as u32;
    const b2: u32 = buf[off + 2] as u32;
    const b3: u32 = buf[off + 3] as u32;
    return (b0 | (b1 << 8)) | ((b2 << 16) | (b3 << 24));
}

fn read_f32le(buf: []u8, off: usize) -> f32 {
    return math.from_bitsf(read_u32le(buf, off));
}

fn read_exact_u8(file: ^fs.File, dst: ^[]u8) -> void {
    match rw.read_exact(file, dst) {
        Ok(_) => { }
        Err(_) => { trap("llm: read failed or unexpected end of file"); }
    }
}

// Read `n` little-endian fp32 values from `file` into a Vec with exact capacity.
// `chunk` is an intermediate byte buffer (length a positive multiple of 4).
fn read_f32_vec(file: ^fs.File, chunk: ^[]u8, n: usize) -> vlib.Vec(f32) {
    const max_floats: usize = chunk.len / 4;
    if max_floats == 0 {
        trap("llm: byte buffer too small for fp32 decoding");
    }
    var dst: vlib.Vec(f32) = vlib.Vec.with_capacity(n);
    var filled: usize = 0;
    while filled < n {
        var count: usize = n - filled;
        if count > max_floats { count = max_floats; }
        const nbytes: usize = count * 4;
        read_exact_u8(file, ^chunk[0..nbytes]);
        const view: []u8 = chunk[0..nbytes];
        var i: usize = 0;
        while i < count {
            dst.push(read_f32le(view, i * 4));
            i = i + 1;
        }
        filled = filled + count;
    }
    return dst;
}

// Read `n` little-endian u32 values (stored as int32 in llm.c files).
fn read_u32_vec(file: ^fs.File, chunk: ^[]u8, n: usize) -> vlib.Vec(u32) {
    const max_words: usize = chunk.len / 4;
    if max_words == 0 {
        trap("llm: byte buffer too small for u32 decoding");
    }
    var dst: vlib.Vec(u32) = vlib.Vec.with_capacity(n);
    var filled: usize = 0;
    while filled < n {
        var count: usize = n - filled;
        if count > max_words { count = max_words; }
        const nbytes: usize = count * 4;
        read_exact_u8(file, ^chunk[0..nbytes]);
        const view: []u8 = chunk[0..nbytes];
        var i: usize = 0;
        while i < count {
            dst.push(read_u32le(view, i * 4));
            i = i + 1;
        }
        filled = filled + count;
    }
    return dst;
}

fn zeros_f32(n: usize) -> vlib.Vec(f32) {
    var dst: vlib.Vec(f32) = vlib.Vec.with_capacity(n);
    var i: usize = 0;
    while i < n {
        dst.push(0.0);
        i = i + 1;
    }
    return dst;
}

fn filled_u32(n: usize, value: u32) -> vlib.Vec(u32) {
    var dst: vlib.Vec(u32) = vlib.Vec.with_capacity(n);
    var i: usize = 0;
    while i < n {
        dst.push(value);
        i = i + 1;
    }
    return dst;
}

// ----------------------------------------------------------------------------
// Configuration, checkpoint and tokenizer loading

fn parse_config(hdr: []u8) -> GPT2Config {
    if read_u32le(hdr, 0) != 20240326 {
        trap("llm: bad model file magic");
    }
    if read_u32le(hdr, 4) != 3 {
        trap("llm: unsupported model file version (expected fp32 version 3)");
    }
    const max_seq_len: usize = read_u32le(hdr, 8) as usize;
    const vocab_size: usize = read_u32le(hdr, 12) as usize;
    const num_layers: usize = read_u32le(hdr, 16) as usize;
    const num_heads: usize = read_u32le(hdr, 20) as usize;
    const channels: usize = read_u32le(hdr, 24) as usize;
    const padded_vocab_size: usize = read_u32le(hdr, 28) as usize;

    // Sanity bounds so the size arithmetic below cannot wrap.
    if max_seq_len == 0 || max_seq_len > 4096 {
        trap("llm: unsupported max_seq_len");
    }
    if vocab_size == 0 || vocab_size > 1000000 {
        trap("llm: unsupported vocab_size");
    }
    if padded_vocab_size < vocab_size || padded_vocab_size > 1000000 {
        trap("llm: unsupported padded_vocab_size");
    }
    if num_layers == 0 || num_layers > 256 {
        trap("llm: unsupported num_layers");
    }
    if num_heads == 0 || num_heads > 256 {
        trap("llm: unsupported num_heads");
    }
    if channels == 0 || channels > 16384 {
        trap("llm: unsupported channels");
    }
    if channels % num_heads != 0 {
        trap("llm: channels must be divisible by num_heads");
    }

    return GPT2Config {
        max_seq_len: max_seq_len,
        vocab_size: vocab_size,
        padded_vocab_size: padded_vocab_size,
        num_layers: num_layers,
        num_heads: num_heads,
        channels: channels,
    };
}

fn param_count(cfg: GPT2Config) -> usize {
    const C: usize = cfg.channels;
    const L: usize = cfg.num_layers;
    const Vp: usize = cfg.padded_vocab_size;
    const maxT: usize = cfg.max_seq_len;
    var total: usize = 0;
    total = total + (Vp * C);              // wte
    total = total + (maxT * C);            // wpe
    total = total + (L * C);               // ln1w
    total = total + (L * C);               // ln1b
    total = total + (L * (3 * C) * C);     // qkvw
    total = total + (L * (3 * C));         // qkvb
    total = total + (L * C * C);           // attprojw
    total = total + (L * C);               // attprojb
    total = total + (L * C);               // ln2w
    total = total + (L * C);               // ln2b
    total = total + (L * (4 * C) * C);     // fcw
    total = total + (L * (4 * C));         // fcb
    total = total + (L * C * (4 * C));     // fcprojw
    total = total + (L * C);               // fcprojb
    total = total + C;                     // lnfw
    total = total + C;                     // lnfb
    return total;
}

fn read_model_header(file: ^fs.File) -> GPT2Config {
    var hdr: [1024]u8;
    read_exact_u8(file, ^hdr[..]);
    return parse_config(hdr[..]);
}

fn load_params(file: ^fs.File, cfg: GPT2Config, chunk: ^[]u8) -> Params {
    const C: usize = cfg.channels;
    const L: usize = cfg.num_layers;
    const Vp: usize = cfg.padded_vocab_size;
    const maxT: usize = cfg.max_seq_len;

    const wte = read_f32_vec(file, chunk, Vp * C);
    const wpe = read_f32_vec(file, chunk, maxT * C);
    const ln1w = read_f32_vec(file, chunk, L * C);
    const ln1b = read_f32_vec(file, chunk, L * C);
    const qkvw = read_f32_vec(file, chunk, L * (3 * C) * C);
    const qkvb = read_f32_vec(file, chunk, L * (3 * C));
    const attprojw = read_f32_vec(file, chunk, L * C * C);
    const attprojb = read_f32_vec(file, chunk, L * C);
    const ln2w = read_f32_vec(file, chunk, L * C);
    const ln2b = read_f32_vec(file, chunk, L * C);
    const fcw = read_f32_vec(file, chunk, L * (4 * C) * C);
    const fcb = read_f32_vec(file, chunk, L * (4 * C));
    const fcprojw = read_f32_vec(file, chunk, L * C * (4 * C));
    const fcprojb = read_f32_vec(file, chunk, L * C);
    const lnfw = read_f32_vec(file, chunk, C);
    const lnfb = read_f32_vec(file, chunk, C);

    return Params {
        wte: wte,
        wpe: wpe,
        ln1w: ln1w,
        ln1b: ln1b,
        qkvw: qkvw,
        qkvb: qkvb,
        attprojw: attprojw,
        attprojb: attprojb,
        ln2w: ln2w,
        ln2b: ln2b,
        fcw: fcw,
        fcb: fcb,
        fcprojw: fcprojw,
        fcprojb: fcprojb,
        lnfw: lnfw,
        lnfb: lnfb,
    };
}

fn alloc_acts(cfg: GPT2Config, B: usize, T: usize) -> Act {
    const C: usize = cfg.channels;
    const NH: usize = cfg.num_heads;
    const Vp: usize = cfg.padded_vocab_size;
    const BT: usize = B * T;
    const BTC: usize = BT * C;
    return Act {
        encoded: zeros_f32(BTC),
        residual_a: zeros_f32(BTC),
        residual_b: zeros_f32(BTC),
        ln: zeros_f32(BTC),
        qkv: zeros_f32(BT * (3 * C)),
        atty: zeros_f32(BTC),
        att: zeros_f32(B * NH * T * T),
        attproj: zeros_f32(BTC),
        fch: zeros_f32(BT * (4 * C)),
        fch_gelu: zeros_f32(BT * (4 * C)),
        fcproj: zeros_f32(BTC),
        logits: zeros_f32(BT * Vp),
        probs: zeros_f32(BT * Vp),
    };
}

fn load_tokenizer(path: str) -> Tokenizer {
    var bytes: vlib.Vec(u8) = match io.read_file_bytes(path) {
        Ok(v) => { v }
        Err(_) => { trap("llm: cannot read tokenizer file"); }
    };
    const flen: usize = bytes.len();
    if flen < 1024 {
        trap("llm: tokenizer file too short");
    }
    const raw: []u8 = bytes[..];
    if read_u32le(raw, 0) != 20240328 {
        trap("llm: bad tokenizer file magic");
    }
    const version: u32 = read_u32le(raw, 4);
    const vocab_size: usize = read_u32le(raw, 8) as usize;
    var eot_token: u32 = 0;
    if version == 1 {
        eot_token = 50256;
    } else if version == 2 {
        eot_token = read_u32le(raw, 12);
    } else {
        trap("llm: unsupported tokenizer file version");
    }
    if vocab_size == 0 || vocab_size > 1000000 {
        trap("llm: unsupported tokenizer vocab size");
    }

    var offsets: vlib.Vec(usize) = vlib.Vec.with_capacity(vocab_size);
    var lens: vlib.Vec(u8) = vlib.Vec.with_capacity(vocab_size);
    var pos: usize = 1024;
    var i: usize = 0;
    while i < vocab_size {
        if pos >= flen {
            trap("llm: truncated tokenizer table");
        }
        const tlen: usize = raw[pos] as usize;
        pos = pos + 1;
        if tlen == 0 || pos + tlen > flen {
            trap("llm: invalid tokenizer token length");
        }
        offsets.push(pos);
        lens.push(tlen as u8);
        pos = pos + tlen;
        i = i + 1;
    }

    return Tokenizer {
        offsets: offsets,
        lens: lens,
        bytes: bytes,
        vocab_size: vocab_size,
        eot_token: eot_token,
    };
}

fn Tokenizer.decode(a: lifetime, self: ref(a, Tokenizer), id: u32) -> str(a) {
    const idx: usize = id as usize;
    if idx >= self.vocab_size {
        return "";
    }
    const off: usize = self.offsets[idx];
    const n: usize = self.lens[idx] as usize;
    const view: []u8 = self.bytes[off..off + n];
    return str.from_bytes(view);
}

fn print_token(tok: ref(Tokenizer), id: u32) -> void {
    const piece: str = tok.decode(id);
    if piece.len == 0 {
        return;
    }
    if piece.len == 1 {
        const b: u8 = piece[0];
        if !(text.is_ascii_print(b) || text.is_ascii_space(b)) {
            return;
        }
    }
    io.print(piece);
}

// ----------------------------------------------------------------------------
// Forward-pass kernels (same math and accumulation order as refs/llm.c)

// Reborrow the mutable slice parameter into the checked vec load/store
// methods.  These tiny wrappers keep the borrow checker happy in loops; a
// call still emits exactly one vector-range check per vector.
pragma(inline)
fn vec_load_mut(z: vec(f32, 8), s: ^[]f32, i: usize) -> vec(f32, 8) {
    return z.load(s, i);
}

pragma(inline)
fn vec_store(z: vec(f32, 8), s: ^[]f32, i: usize, v: vec(f32, 8)) -> void {
    z.store(s, i, v);
}

fn encoder_forward(out: ^[]f32, inp: []u32, wte: []f32, wpe: []f32,
                   B: usize, T: usize, C: usize, V: usize) -> void {
    var z: vec(f32, 8);
    var b: usize = 0;
    while b < B {
        var t: usize = 0;
        while t < T {
            const out_bt: usize = b * T * C + t * C;
            const ix_u32: u32 = inp[b * T + t];
            const ix: usize = ix_u32 as usize;
            if ix >= V {
                trap("llm: input token out of range");
            }
            const wte_ix: usize = ix * C;
            const wpe_t: usize = t * C;
            var i: usize = 0;
            while i + 8 <= C {
                const a: vec(f32, 8) = z.load(wte, wte_ix + i);
                const bvec: vec(f32, 8) = z.load(wpe, wpe_t + i);
                vec_store(z, out, out_bt + i, a + bvec);
                i = i + 8;
            }
            while i < C {
                out[out_bt + i] = wte[wte_ix + i] + wpe[wpe_t + i];
                i = i + 1;
            }
            t = t + 1;
        }
        b = b + 1;
    }
}

fn layernorm_forward(out: ^[]f32, inp: []f32, weight: []f32, bias: []f32,
                     B: usize, T: usize, C: usize) -> void {
    const eps: f32 = 1e-5;
    const inv_c: f32 = 1.0 / (C as f32);
    var z: vec(f32, 8);
    var b: usize = 0;
    while b < B {
        var t: usize = 0;
        while t < T {
            const base: usize = b * T * C + t * C;
            var i: usize = 0;
            var macc: vec(f32, 8) = z.splat(0.0);
            while i + 8 <= C {
                macc = macc + z.load(inp, base + i);
                i = i + 8;
            }
            var m: f32 = macc.reduce_add();
            while i < C {
                m = m + inp[base + i];
                i = i + 1;
            }
            m = m * inv_c;
            const mv: vec(f32, 8) = z.splat(m);
            i = 0;
            var vacc: vec(f32, 8) = z.splat(0.0);
            while i + 8 <= C {
                const d: vec(f32, 8) = z.load(inp, base + i) - mv;
                vacc = vacc + d * d;
                i = i + 8;
            }
            var v: f32 = vacc.reduce_add();
            while i < C {
                const xshift: f32 = inp[base + i] - m;
                v = v + xshift * xshift;
                i = i + 1;
            }
            v = v * inv_c;
            const s: f32 = 1.0 / math.sqrtf(v + eps);
            const sv: vec(f32, 8) = z.splat(s);
            i = 0;
            while i + 8 <= C {
                const xv: vec(f32, 8) = z.load(inp, base + i);
                const wv: vec(f32, 8) = z.load(weight, i);
                const bv: vec(f32, 8) = z.load(bias, i);
                const nv: vec(f32, 8) = sv * (xv - mv);
                vec_store(z, out, base + i, nv * wv + bv);
                i = i + 8;
            }
            while i < C {
                const n: f32 = s * (inp[base + i] - m);
                out[base + i] = n * weight[i] + bias[i];
                i = i + 1;
            }
            t = t + 1;
        }
        b = b + 1;
    }
}

fn matmul_forward_naive(out: ^[]f32, inp: []f32, weight: []f32, bias: []f32,
                        has_bias: bool, B: usize, T: usize, C: usize, OC: usize) -> void {
    const BT: usize = B * T;
    var z: vec(f32, 8);
    var bt: usize = 0;
    while bt < BT {
        var o: usize = 0;
        while o < OC {
            var val: f32 = 0.0;
            if has_bias {
                val = bias[o];
            }
            const in_row: usize = bt * C;
            const w_row: usize = o * C;
            var i: usize = 0;
            var acc: vec(f32, 8) = z.splat(0.0);
            while i + 8 <= C {
                const iv: vec(f32, 8) = z.load(inp, in_row + i);
                const wv: vec(f32, 8) = z.load(weight, w_row + i);
                acc = acc + iv * wv;
                i = i + 8;
            }
            val = val + acc.reduce_add();
            while i < C {
                val = val + inp[in_row + i] * weight[w_row + i];
                i = i + 1;
            }
            out[bt * OC + o] = val;
            o = o + 1;
        }
        bt = bt + 1;
    }
}

// Port of matmul_forward() from refs/llm.c/train_gpt2.c: when B*T is a
// multiple of 8, keep 8 outputs in registers per weight load.  Each output
// still accumulates over i in ascending order, so the result is bit-identical
// to the naive loop.
fn matmul_forward(out: ^[]f32, inp: []f32, weight: []f32, bias: []f32,
                  has_bias: bool, B: usize, T: usize, C: usize, OC: usize) -> void {
    const BT: usize = B * T;
    const U: usize = 8;
    if BT % U != 0 {
        matmul_forward_naive(out, inp, weight, bias, has_bias, B, T, C, OC);
        return;
    }
    var z: vec(f32, 8);
    var obt: usize = 0;
    while obt < BT {
        const in0: usize = (obt + 0) * C;
        const in1: usize = (obt + 1) * C;
        const in2: usize = (obt + 2) * C;
        const in3: usize = (obt + 3) * C;
        const in4: usize = (obt + 4) * C;
        const in5: usize = (obt + 5) * C;
        const in6: usize = (obt + 6) * C;
        const in7: usize = (obt + 7) * C;
        var o: usize = 0;
        while o < OC {
            var a0: vec(f32, 8) = z.splat(0.0);
            var a1: vec(f32, 8) = z.splat(0.0);
            var a2: vec(f32, 8) = z.splat(0.0);
            var a3: vec(f32, 8) = z.splat(0.0);
            var a4: vec(f32, 8) = z.splat(0.0);
            var a5: vec(f32, 8) = z.splat(0.0);
            var a6: vec(f32, 8) = z.splat(0.0);
            var a7: vec(f32, 8) = z.splat(0.0);
            const w_row: usize = o * C;
            var i: usize = 0;
            while i + 8 <= C {
                const wv: vec(f32, 8) = z.load(weight, w_row + i);
                a0 = a0 + z.load(inp, in0 + i) * wv;
                a1 = a1 + z.load(inp, in1 + i) * wv;
                a2 = a2 + z.load(inp, in2 + i) * wv;
                a3 = a3 + z.load(inp, in3 + i) * wv;
                a4 = a4 + z.load(inp, in4 + i) * wv;
                a5 = a5 + z.load(inp, in5 + i) * wv;
                a6 = a6 + z.load(inp, in6 + i) * wv;
                a7 = a7 + z.load(inp, in7 + i) * wv;
                i = i + 8;
            }
            var acc0: f32 = a0.reduce_add();
            var acc1: f32 = a1.reduce_add();
            var acc2: f32 = a2.reduce_add();
            var acc3: f32 = a3.reduce_add();
            var acc4: f32 = a4.reduce_add();
            var acc5: f32 = a5.reduce_add();
            var acc6: f32 = a6.reduce_add();
            var acc7: f32 = a7.reduce_add();
            while i < C {
                const w: f32 = weight[w_row + i];
                acc0 = acc0 + inp[in0 + i] * w;
                acc1 = acc1 + inp[in1 + i] * w;
                acc2 = acc2 + inp[in2 + i] * w;
                acc3 = acc3 + inp[in3 + i] * w;
                acc4 = acc4 + inp[in4 + i] * w;
                acc5 = acc5 + inp[in5 + i] * w;
                acc6 = acc6 + inp[in6 + i] * w;
                acc7 = acc7 + inp[in7 + i] * w;
                i = i + 1;
            }
            if has_bias {
                const bv: f32 = bias[o];
                acc0 = acc0 + bv;
                acc1 = acc1 + bv;
                acc2 = acc2 + bv;
                acc3 = acc3 + bv;
                acc4 = acc4 + bv;
                acc5 = acc5 + bv;
                acc6 = acc6 + bv;
                acc7 = acc7 + bv;
            }
            out[(obt + 0) * OC + o] = acc0;
            out[(obt + 1) * OC + o] = acc1;
            out[(obt + 2) * OC + o] = acc2;
            out[(obt + 3) * OC + o] = acc3;
            out[(obt + 4) * OC + o] = acc4;
            out[(obt + 5) * OC + o] = acc5;
            out[(obt + 6) * OC + o] = acc6;
            out[(obt + 7) * OC + o] = acc7;
            o = o + 1;
        }
        obt = obt + U;
    }
}

fn attention_forward(out: ^[]f32, att: ^[]f32, inp: []f32,
                     B: usize, T: usize, C: usize, NH: usize) -> void {
    var z: vec(f32, 8);
    const C3: usize = C * 3;
    const hs: usize = C / NH;
    const scale: f32 = 1.0 / math.sqrtf(hs as f32);
    var b: usize = 0;
    while b < B {
        var t: usize = 0;
        while t < T {
            var h: usize = 0;
            while h < NH {
                const qbase: usize = b * T * C3 + t * C3 + h * hs;
                const att_base: usize = b * NH * T * T + h * T * T + t * T;

                // pass 1: query dot key and row maximum
                var maxval: f32 = -10000.0;
                var t2: usize = 0;
                while t2 <= t {
                    const kbase: usize = b * T * C3 + t2 * C3 + h * hs + C;
                    var i: usize = 0;
                    var acc: vec(f32, 8) = z.splat(0.0);
                    while i + 8 <= hs {
                        acc = acc + z.load(inp, qbase + i) * z.load(inp, kbase + i);
                        i = i + 8;
                    }
                    var val: f32 = acc.reduce_add();
                    while i < hs {
                        val = val + inp[qbase + i] * inp[kbase + i];
                        i = i + 1;
                    }
                    val = val * scale;
                    if val > maxval {
                        maxval = val;
                    }
                    att[att_base + t2] = val;
                    t2 = t2 + 1;
                }

                // pass 2: exponentials and sum
                var expsum: f32 = 0.0;
                t2 = 0;
                while t2 <= t {
                    const expv: f32 = math.expf(att[att_base + t2] - maxval);
                    expsum = expsum + expv;
                    att[att_base + t2] = expv;
                    t2 = t2 + 1;
                }
                var inv: f32 = 0.0;
                if expsum != 0.0 {
                    inv = 1.0 / expsum;
                }

                // pass 3: normalize with causal mask over all T columns
                var t3: usize = 0;
                while t3 < T {
                    if t3 <= t {
                        att[att_base + t3] = att[att_base + t3] * inv;
                    } else {
                        att[att_base + t3] = 0.0;
                    }
                    t3 = t3 + 1;
                }

                // pass 4: weighted sum of values
                const obase: usize = b * T * C + t * C + h * hs;
                var i: usize = 0;
                while i + 8 <= hs {
                    var acc: vec(f32, 8) = z.splat(0.0);
                    var ts: usize = 0;
                    while ts <= t {
                        const vbase: usize = b * T * C3 + ts * C3 + h * hs + C * 2;
                        const av: f32 = att[att_base + ts];
                        acc = acc + z.splat(av) * z.load(inp, vbase + i);
                        ts = ts + 1;
                    }
                    vec_store(z, out, obase + i, acc);
                    i = i + 8;
                }
                while i < hs {
                    var accs: f32 = 0.0;
                    var ts: usize = 0;
                    while ts <= t {
                        const vbase: usize = b * T * C3 + ts * C3 + h * hs + C * 2;
                        const av: f32 = att[att_base + ts];
                        accs = accs + av * inp[vbase + i];
                        ts = ts + 1;
                    }
                    out[obase + i] = accs;
                    i = i + 1;
                }
                h = h + 1;
            }
            t = t + 1;
        }
        b = b + 1;
    }
}

fn gelu_forward(out: ^[]f32, inp: []f32, N: usize) -> void {
    const scale: f32 = math.sqrtf((2.0 / 3.14159265358979323846) as f32);
    var z: vec(f32, 8);
    const cv: vec(f32, 8) = z.splat(0.044715);
    const sv: vec(f32, 8) = z.splat(scale);
    const zero_idx: usize = 0;
    var i: usize = 0;
    while i + 8 <= N {
        const x: vec(f32, 8) = z.load(inp, i);
        const cube: vec(f32, 8) = cv * x * x * x;
        const arg: vec(f32, 8) = sv * (x + cube);
        const xa: [8]f32 = x.to_array();
        const ta: [8]f32 = arg.to_array();
        var oa: [8]f32 = [..];
        var j: usize = 0;
        while j < 8 {
            oa[j] = 0.5 * xa[j] * (1.0 + math.tanhf(ta[j]));
            j = j + 1;
        }
        const ovals: []f32 = oa[..];
        const ov: vec(f32, 8) = z.load(ovals, zero_idx);
        vec_store(z, out, i, ov);
        i = i + 8;
    }
    while i < N {
        const x: f32 = inp[i];
        const cube: f32 = 0.044715 * x * x * x;
        out[i] = 0.5 * x * (1.0 + math.tanhf(scale * (x + cube)));
        i = i + 1;
    }
}

fn residual_forward(out: ^[]f32, inp1: []f32, inp2: []f32, N: usize) -> void {
    var z: vec(f32, 8);
    var i: usize = 0;
    while i + 8 <= N {
        const a: vec(f32, 8) = z.load(inp1, i);
        const b: vec(f32, 8) = z.load(inp2, i);
        vec_store(z, out, i, a + b);
        i = i + 8;
    }
    while i < N {
        out[i] = inp1[i] + inp2[i];
        i = i + 1;
    }
}

fn softmax_forward(probs: ^[]f32, logits: []f32, B: usize, T: usize, V: usize, Vp: usize) -> void {
    const BT: usize = B * T;
    var bt: usize = 0;
    while bt < BT {
        const base: usize = bt * Vp;
        var maxval: f32 = -10000.0;
        var i: usize = 0;
        while i < V {
            if logits[base + i] > maxval {
                maxval = logits[base + i];
            }
            i = i + 1;
        }
        var sum: f32 = 0.0;
        i = 0;
        while i < V {
            const e: f32 = math.expf(logits[base + i] - maxval);
            probs[base + i] = e;
            sum = sum + e;
            i = i + 1;
        }
        i = 0;
        while i < V {
            probs[base + i] = probs[base + i] / sum;
            i = i + 1;
        }
        i = V;
        while i < Vp {
            probs[base + i] = 0.0;
            i = i + 1;
        }
        bt = bt + 1;
    }
}

fn crossentropy_mean(probs: []f32, targets: []u32,
                     B: usize, T: usize, V: usize, Vp: usize) -> f32 {
    const BT: usize = B * T;
    var total: f32 = 0.0;
    var bt: usize = 0;
    while bt < BT {
        const ix_u32: u32 = targets[bt];
        const ix: usize = ix_u32 as usize;
        if ix >= V {
            trap("llm: target token out of range");
        }
        total = total + (-math.logf(probs[bt * Vp + ix]));
        bt = bt + 1;
    }
    return total / (BT as f32);
}

// The complete GPT-2 forward pass.  `tokens` has B*T entries, each < V.
fn gpt2_forward(m: ref(Model), var act: mut(Act), tokens: []u32, B: usize, T: usize) -> void {
    const cfg: GPT2Config = m.cfg;
    const C: usize = cfg.channels;
    const L: usize = cfg.num_layers;
    const NH: usize = cfg.num_heads;
    const V: usize = cfg.vocab_size;
    const Vp: usize = cfg.padded_vocab_size;
    const BT: usize = B * T;
    const BTC: usize = BT * C;
    const BT4C: usize = BT * (4 * C);

    encoder_forward(^act.encoded[..], tokens, m.p.wte[..], m.p.wpe[..], B, T, C, V);

    var l: usize = 0;
    while l < L {
        const c_off: usize = l * C;
        const c3_off: usize = l * (3 * C);
        const cc_off: usize = l * C * C;
        const c3c_off: usize = l * (3 * C) * C;
        const c4c_off: usize = l * (4 * C) * C;
        const c4_off: usize = l * (4 * C);
        const cc4_off: usize = l * C * (4 * C);

        // ln1 on the residual stream
        if l == 0 {
            layernorm_forward(^act.ln[..], act.encoded[..], m.p.ln1w[c_off..c_off + C],
                              m.p.ln1b[c_off..c_off + C], B, T, C);
        } else {
            layernorm_forward(^act.ln[..], act.residual_a[..], m.p.ln1w[c_off..c_off + C],
                              m.p.ln1b[c_off..c_off + C], B, T, C);
        }

        // qkv projection and causal attention
        matmul_forward(^act.qkv[..], act.ln[..], m.p.qkvw[c3c_off..c3c_off + (3 * C) * C],
                       m.p.qkvb[c3_off..c3_off + 3 * C], true, B, T, C, 3 * C);
        attention_forward(^act.atty[..], ^act.att[..], act.qkv[..], B, T, C, NH);
        matmul_forward(^act.attproj[..], act.atty[..], m.p.attprojw[cc_off..cc_off + C * C],
                       m.p.attprojb[c_off..c_off + C], true, B, T, C, C);

        // residual2 = residual + attn_proj
        if l == 0 {
            residual_forward(^act.residual_b[..], act.encoded[..], act.attproj[..], BTC);
        } else {
            residual_forward(^act.residual_b[..], act.residual_a[..], act.attproj[..], BTC);
        }

        // ln2 + MLP (c_fc, GELU, c_proj) + residual3
        layernorm_forward(^act.ln[..], act.residual_b[..], m.p.ln2w[c_off..c_off + C],
                          m.p.ln2b[c_off..c_off + C], B, T, C);
        matmul_forward(^act.fch[..], act.ln[..], m.p.fcw[c4c_off..c4c_off + (4 * C) * C],
                       m.p.fcb[c4_off..c4_off + 4 * C], true, B, T, C, 4 * C);
        gelu_forward(^act.fch_gelu[..], act.fch[..], BT4C);
        matmul_forward(^act.fcproj[..], act.fch_gelu[..], m.p.fcprojw[cc4_off..cc4_off + C * (4 * C)],
                       m.p.fcprojb[c_off..c_off + C], true, B, T, 4 * C, C);
        residual_forward(^act.residual_a[..], act.residual_b[..], act.fcproj[..], BTC);

        l = l + 1;
    }

    // final layernorm, tied output projection (wte), and softmax
    layernorm_forward(^act.ln[..], act.residual_a[..], m.p.lnfw[..], m.p.lnfb[..], B, T, C);
    matmul_forward(^act.logits[..], act.ln[..], m.p.wte[..], m.p.lnfw[..], false, B, T, C, Vp);
    softmax_forward(^act.probs[..], act.logits[..], B, T, V, Vp);
}

// ---- Single-token decode with a KV cache ----

fn encoder_token(out: ^[]f32, tok: u32, pos: usize, wte: []f32, wpe: []f32,
                 C: usize, V: usize) -> void {
    const ix: usize = tok as usize;
    if ix >= V {
        trap("llm: input token out of range");
    }
    const wte_ix: usize = ix * C;
    const wpe_ix: usize = pos * C;
    var z: vec(f32, 8);
    var i: usize = 0;
    while i + 8 <= C {
        const a: vec(f32, 8) = z.load(wte, wte_ix + i);
        const b: vec(f32, 8) = z.load(wpe, wpe_ix + i);
        vec_store(z, out, i, a + b);
        i = i + 8;
    }
    while i < C {
        out[i] = wte[wte_ix + i] + wpe[wpe_ix + i];
        i = i + 1;
    }
}

fn add_inplace(x: ^[]f32, y: []f32, N: usize) -> void {
    var z: vec(f32, 8);
    var i: usize = 0;
    while i + 8 <= N {
        const xv: vec(f32, 8) = vec_load_mut(z, x, i);
        const yv: vec(f32, 8) = z.load(y, i);
        vec_store(z, x, i, xv + yv);
        i = i + 8;
    }
    while i < N {
        x[i] = x[i] + y[i];
        i = i + 1;
    }
}

fn copy_range(dst: ^[]f32, dst_off: usize, src: []f32, src_off: usize, N: usize) -> void {
    var z: vec(f32, 8);
    var i: usize = 0;
    while i + 8 <= N {
        const v: vec(f32, 8) = z.load(src, src_off + i);
        vec_store(z, dst, dst_off + i, v);
        i = i + 8;
    }
    while i < N {
        dst[dst_off + i] = src[src_off + i];
        i = i + 1;
    }
}

fn attention_single(out: ^[]f32, scores: ^[]f32, qkv: []f32, cache: []f32,
                    layer: usize, T_max: usize, pos: usize,
                    C: usize, NH: usize) -> void {
    var z: vec(f32, 8);
    const hs: usize = C / NH;
    const scale: f32 = 1.0 / math.sqrtf(hs as f32);
    const layer_base: usize = layer * T_max * (2 * C);
    var h: usize = 0;
    while h < NH {
        const qbase: usize = h * hs;
        var maxval: f32 = -10000.0;
        var t2: usize = 0;
        while t2 <= pos {
            const kbase: usize = layer_base + t2 * (2 * C) + h * hs;
            var i: usize = 0;
            var acc: vec(f32, 8) = z.splat(0.0);
            while i + 8 <= hs {
                acc = acc + z.load(qkv, qbase + i) * z.load(cache, kbase + i);
                i = i + 8;
            }
            var val: f32 = acc.reduce_add();
            while i < hs {
                val = val + qkv[qbase + i] * cache[kbase + i];
                i = i + 1;
            }
            val = val * scale;
            if val > maxval {
                maxval = val;
            }
            scores[t2] = val;
            t2 = t2 + 1;
        }
        var expsum: f32 = 0.0;
        t2 = 0;
        while t2 <= pos {
            const expv: f32 = math.expf(scores[t2] - maxval);
            expsum = expsum + expv;
            scores[t2] = expv;
            t2 = t2 + 1;
        }
        var inv: f32 = 0.0;
        if expsum != 0.0 {
            inv = 1.0 / expsum;
        }
        t2 = 0;
        while t2 <= pos {
            scores[t2] = scores[t2] * inv;
            t2 = t2 + 1;
        }
        const obase: usize = h * hs;
        var i: usize = 0;
        while i + 8 <= hs {
            var acc: vec(f32, 8) = z.splat(0.0);
            var ts: usize = 0;
            while ts <= pos {
                const vbase: usize = layer_base + ts * (2 * C) + C + h * hs;
                const av: f32 = scores[ts];
                acc = acc + z.splat(av) * z.load(cache, vbase + i);
                ts = ts + 1;
            }
            vec_store(z, out, obase + i, acc);
            i = i + 8;
        }
        while i < hs {
            var accs: f32 = 0.0;
            var ts: usize = 0;
            while ts <= pos {
                const vbase: usize = layer_base + ts * (2 * C) + C + h * hs;
                const av: f32 = scores[ts];
                accs = accs + av * cache[vbase + i];
                ts = ts + 1;
            }
            out[obase + i] = accs;
            i = i + 1;
        }
        h = h + 1;
    }
}

fn alloc_decode(cfg: GPT2Config, T_max: usize) -> Decode {
    const C: usize = cfg.channels;
    const L: usize = cfg.num_layers;
    const Vp: usize = cfg.padded_vocab_size;
    return Decode {
        kv_cache: zeros_f32(L * T_max * (2 * C)),
        hidden: zeros_f32(C),
        ln_buf: zeros_f32(C),
        qkv_buf: zeros_f32(3 * C),
        atty_buf: zeros_f32(C),
        attproj_buf: zeros_f32(C),
        fch_buf: zeros_f32(4 * C),
        gelu_buf: zeros_f32(4 * C),
        fcproj_buf: zeros_f32(C),
        scores: zeros_f32(T_max),
        logits: zeros_f32(Vp),
        probs: zeros_f32(Vp),
    };
}

fn gpt2_decode_step(m: ref(Model), var d: mut(Decode), token: u32, pos: usize) -> void {
    const cfg: GPT2Config = m.cfg;
    const C: usize = cfg.channels;
    const L: usize = cfg.num_layers;
    const NH: usize = cfg.num_heads;
    const V: usize = cfg.vocab_size;
    const Vp: usize = cfg.padded_vocab_size;
    const T_max: usize = d.scores.len();
    if pos >= T_max {
        trap("llm: decode position out of range");
    }
    encoder_token(^d.hidden[..], token, pos, m.p.wte[..], m.p.wpe[..], C, V);
    var l: usize = 0;
    while l < L {
        const c_off: usize = l * C;
        const c3_off: usize = l * (3 * C);
        const cc_off: usize = l * C * C;
        const c3c_off: usize = l * (3 * C) * C;
        const c4c_off: usize = l * (4 * C) * C;
        const c4_off: usize = l * (4 * C);
        const cc4_off: usize = l * C * (4 * C);

        layernorm_forward(^d.ln_buf[..], d.hidden[..], m.p.ln1w[c_off..c_off + C],
                          m.p.ln1b[c_off..c_off + C], 1, 1, C);
        matmul_forward(^d.qkv_buf[..], d.ln_buf[..], m.p.qkvw[c3c_off..c3c_off + (3 * C) * C],
                       m.p.qkvb[c3_off..c3_off + 3 * C], true, 1, 1, C, 3 * C);

        const kv_base: usize = (l * T_max + pos) * (2 * C);
        copy_range(^d.kv_cache[..], kv_base, d.qkv_buf[..], C, C);
        copy_range(^d.kv_cache[..], kv_base + C, d.qkv_buf[..], 2 * C, C);
        attention_single(^d.atty_buf[..], ^d.scores[..], d.qkv_buf[..], d.kv_cache[..],
                         l, T_max, pos, C, NH);

        matmul_forward(^d.attproj_buf[..], d.atty_buf[..], m.p.attprojw[cc_off..cc_off + C * C],
                       m.p.attprojb[c_off..c_off + C], true, 1, 1, C, C);
        add_inplace(^d.hidden[..], d.attproj_buf[..], C);

        layernorm_forward(^d.ln_buf[..], d.hidden[..], m.p.ln2w[c_off..c_off + C],
                          m.p.ln2b[c_off..c_off + C], 1, 1, C);
        matmul_forward(^d.fch_buf[..], d.ln_buf[..], m.p.fcw[c4c_off..c4c_off + (4 * C) * C],
                       m.p.fcb[c4_off..c4_off + 4 * C], true, 1, 1, C, 4 * C);
        gelu_forward(^d.gelu_buf[..], d.fch_buf[..], 4 * C);
        matmul_forward(^d.fcproj_buf[..], d.gelu_buf[..], m.p.fcprojw[cc4_off..cc4_off + C * (4 * C)],
                       m.p.fcprojb[c_off..c_off + C], true, 1, 1, 4 * C, C);
        add_inplace(^d.hidden[..], d.fcproj_buf[..], C);

        l = l + 1;
    }
    layernorm_forward(^d.ln_buf[..], d.hidden[..], m.p.lnfw[..], m.p.lnfb[..], 1, 1, C);
    matmul_forward(^d.logits[..], d.ln_buf[..], m.p.wte[..], m.p.lnfw[..], false, 1, 1, C, Vp);
    softmax_forward(^d.probs[..], d.logits[..], 1, 1, V, Vp);
}

// ----------------------------------------------------------------------------
// Sampler, checks and commands

fn sample_mult(probs: []f32, off: usize, n: usize, coin: f32) -> usize {
    var cdf: f32 = 0.0;
    var i: usize = 0;
    while i < n {
        cdf = cdf + probs[off + i];
        if coin < cdf {
            return i;
        }
        i = i + 1;
    }
    return n - 1;
}

fn print_kv_u(label: str, val: usize) -> void {
    const vs: text.String = text.String.format(&val);
    var line: text.String = text.String.from_str(label);
    line.push_str(vs.as_str());
    io.println(line.as_str());
}

fn print_config(cfg: GPT2Config, nparams: usize) -> void {
    io.println("[GPT-2]");
    print_kv_u("max_seq_len: ", cfg.max_seq_len);
    print_kv_u("vocab_size: ", cfg.vocab_size);
    print_kv_u("padded_vocab_size: ", cfg.padded_vocab_size);
    print_kv_u("num_layers: ", cfg.num_layers);
    print_kv_u("num_heads: ", cfg.num_heads);
    print_kv_u("channels: ", cfg.channels);
    print_kv_u("num_parameters: ", nparams);
}

fn usage() -> void {
    io.println("usage: llm generate [--no-kv-cache] <model.bin> <tokenizer.bin> [num_tokens] [seed]");
    io.println("       llm check <model.bin> <debug_state.bin>");
}

fn main() -> i32 {
    const args = os.args();
    if args.len() < 2 {
        usage();
        return 2;
    }
    const cmd: str = match args.get(1) {
        Some(s) => { s }
        None => { usage(); return 2; }
    };
    if cmd == "check" {
        if args.len() < 4 {
            usage();
            return 2;
        }
        const model_path: str = match args.get(2) {
            Some(s) => { s }
            None => { usage(); return 2; }
        };
        const state_path: str = match args.get(3) {
            Some(s) => { s }
            None => { usage(); return 2; }
        };
        return cmd_check(model_path, state_path);
    }
    if cmd == "generate" {
        var idx: usize = 2;
        var use_kv: bool = true;
        if args.len() >= 3 {
            const a2: str = match args.get(2) { Some(s) => { s } None => { "" } };
            if a2 == "--no-kv-cache" {
                use_kv = false;
                idx = 3;
            }
        }
        if args.len() < idx + 2 {
            usage();
            return 2;
        }
        const model_path: str = match args.get(idx) {
            Some(s) => { s }
            None => { usage(); return 2; }
        };
        const tok_path: str = match args.get(idx + 1) {
            Some(s) => { s }
            None => { usage(); return 2; }
        };
        var num_tokens: usize = 16;
        var seed: u64 = 1337;
        if args.len() > idx + 2 {
            const s_tok: str = match args.get(idx + 2) { Some(s) => { s } None => { "" } };
            num_tokens = match num.parse_usize(s_tok) {
                Ok(v) => { v }
                Err(_) => { usage(); return 2; }
            };
        }
        if args.len() > idx + 3 {
            const s_seed: str = match args.get(idx + 3) { Some(s) => { s } None => { "" } };
            seed = match num.parse_u64(s_seed) {
                Ok(v) => { v }
                Err(_) => { usage(); return 2; }
            };
        }
        if args.len() > idx + 4 {
            usage();
            return 2;
        }
        return cmd_generate(model_path, tok_path, num_tokens, seed, use_kv);
    }
    usage();
    return 2;
}

fn cmd_check(model_path: str, state_path: str) -> i32 {
    var model_file: fs.File = match fs.File.open(model_path) {
        Ok(f) => { f }
        Err(_) => { io.eprintln("llm: cannot open model file"); return 2; }
    };
    const cfg: GPT2Config = read_model_header(^model_file);
    print_config(cfg, param_count(cfg));

    var state_file: fs.File = match fs.File.open(state_path) {
        Ok(f) => { f }
        Err(_) => { io.eprintln("llm: cannot open debug state file"); return 2; }
    };
    var shdr: [1024]u8;
    read_exact_u8(^state_file, ^shdr[..]);
    if read_u32le(shdr[..], 0) != 20240327 {
        trap("llm: bad debug state magic");
    }
    if read_u32le(shdr[..], 4) != 2 {
        trap("llm: unsupported debug state version");
    }
    const B: usize = read_u32le(shdr[..], 8) as usize;
    const T: usize = read_u32le(shdr[..], 12) as usize;
    if B == 0 || B > 1024 || T == 0 || T > cfg.max_seq_len {
        trap("llm: unsupported debug state B/T");
    }
    const BT: usize = B * T;
    const V: usize = cfg.vocab_size;
    const Vp: usize = cfg.padded_vocab_size;

    var chunk: [65536]u8;
    const params = load_params(^model_file, cfg, ^chunk[..]);
    const model = Model { cfg: cfg, p: params };
    var acts = alloc_acts(cfg, B, T);

    // state file: x, y, expected_logits (unpadded V), expected_loss, grads
    const x: vlib.Vec(u32) = read_u32_vec(^state_file, ^chunk[..], BT);
    const y: vlib.Vec(u32) = read_u32_vec(^state_file, ^chunk[..], BT);
    const expected: vlib.Vec(f32) = read_f32_vec(^state_file, ^chunk[..], BT * V);
    var loss_buf: [4]u8;
    read_exact_u8(^state_file, ^loss_buf[..]);
    const expected_loss: f32 = read_f32le(loss_buf[..], 0);

    gpt2_forward(&model, ^acts, x[..], B, T);

    // Compare logits against the reference, tolerance 1e-2 as test_gpt2.c.
    const expected_s: []f32 = expected[..];
    const logits_s: []f32 = acts.logits[..];
    var maxdiff: f32 = 0.0;
    var logits_ok: bool = true;
    var mismatch_bt: usize = 0;
    var mismatch_v: usize = 0;
    var mismatch_got: f32 = 0.0;
    var mismatch_want: f32 = 0.0;
    var bt: usize = 0;
    while bt < BT {
        var v: usize = 0;
        while v < V {
            const want: f32 = expected_s[bt * V + v];
            const got: f32 = logits_s[bt * Vp + v];
            const diff: f32 = math.fabsf(want - got);
            if diff > maxdiff {
                maxdiff = diff;
            }
            if diff >= 0.01 && logits_ok {
                logits_ok = false;
                mismatch_bt = bt;
                mismatch_v = v;
                mismatch_got = got;
                mismatch_want = want;
            }
            v = v + 1;
        }
        bt = bt + 1;
    }
    var allok: bool = true;
    if logits_ok {
        io.print("OK (LOGITS), max_diff = ");
        io.println(text.String.format(&maxdiff).as_str());
    } else {
        io.print("NOT OK (LOGITS), max_diff = ");
        io.println(text.String.format(&maxdiff).as_str());
        io.print("MISMATCH AT INDEX bt=");
        io.print(text.String.format(&mismatch_bt).as_str());
        io.print(" v=");
        io.print(text.String.format(&mismatch_v).as_str());
        io.print(" got=");
        io.print(text.String.format(&mismatch_got).as_str());
        io.print(" want=");
        io.println(text.String.format(&mismatch_want).as_str());
        allok = false;
    }

    const mean_loss: f32 = crossentropy_mean(acts.probs[..], y[..], B, T, V, Vp);
    const loss_diff: f32 = math.fabsf(mean_loss - expected_loss);
    if loss_diff >= 0.01 {
        io.print("LOSS MISMATCH: actual=");
        io.print(text.String.format(&mean_loss).as_str());
        io.print(" expected=");
        io.println(text.String.format(&expected_loss).as_str());
        allok = false;
    } else {
        io.print("LOSS OK: actual=");
        io.print(text.String.format(&mean_loss).as_str());
        io.print(" expected=");
        io.println(text.String.format(&expected_loss).as_str());
    }

    if allok {
        io.println("overall okay: 1");
        return 0;
    }
    io.println("overall okay: 0");
    return 1;
}

fn cmd_generate(model_path: str, tok_path: str, num_tokens: usize, seed: u64,
                use_kv: bool) -> i32 {
    var model_file: fs.File = match fs.File.open(model_path) {
        Ok(f) => { f }
        Err(_) => { io.eprintln("llm: cannot open model file"); return 2; }
    };
    const cfg: GPT2Config = read_model_header(^model_file);
    print_config(cfg, param_count(cfg));

    if num_tokens > cfg.max_seq_len {
        io.eprintln("llm: num_tokens exceeds max_seq_len");
        return 2;
    }
    const T_max: usize = if num_tokens == 0 { 1 } else { num_tokens };
    const V: usize = cfg.vocab_size;
    const Vp: usize = cfg.padded_vocab_size;

    var chunk: [65536]u8;
    const params = load_params(^model_file, cfg, ^chunk[..]);
    const model = Model { cfg: cfg, p: params };
    const tok = load_tokenizer(tok_path);

    if use_kv {
        var dec = alloc_decode(cfg, T_max);
        var rng = Rng.new(seed);
        io.println("generating:");
        io.println("---");
        var token: u32 = tok.eot_token;
        var step: usize = 0;
        while step < num_tokens {
            gpt2_decode_step(&model, ^dec, token, step);
            const coin: f32 = rng.next_f32();
            const next_id: u32 = sample_mult(dec.probs[..], 0, V, coin) as u32;
            print_token(&tok, next_id);
            token = next_id;
            step = step + 1;
        }
        io.println("");
        io.println("---");
        return 0;
    }

    // --no-kv-cache: recompute the full B=1,T=T_max sequence each token,
    // matching refs/llm.c/train_gpt2.c's reference sampler.
    var acts = alloc_acts(cfg, 1, T_max);
    var tokens: vlib.Vec(u32) = filled_u32(T_max, tok.eot_token);
    var rng = Rng.new(seed);
    io.println("generating:");
    io.println("---");
    var step: usize = 0;
    while step < num_tokens {
        gpt2_forward(&model, ^acts, tokens[..], 1, T_max);
        const coin: f32 = rng.next_f32();
        const next_id: u32 = sample_mult(acts.probs[..], step * Vp, V, coin) as u32;
        print_token(&tok, next_id);
        if step + 1 < T_max {
            tokens[step + 1] = next_id;
        }
        step = step + 1;
    }
    io.println("");
    io.println("---");
    return 0;
}
