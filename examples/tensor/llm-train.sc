// llm-train.sc: CPU fp32 GPT-2 training/finetuning in Craft, ported from
// refs/llm.c/train_gpt2.c.
//
// Loads the version-3 GPT-2 checkpoint format used by examples/llm
// (gpt2_124M.bin), trains with AdamW, and writes a version-3 checkpoint that
// examples/llm can load and run (generate/check).
//
// The token file, when given, uses the llm.c shard format:
//   header 1024 bytes: magic 20240520, version 1, ntok, ... | ntok u16 tokens
// With no token file (or "-"), deterministic synthetic tokens in [0, V) are
// used so the example still runs.
//
// Build:
//   compiler/build/craft build --target linux-x86_64 --release \
//       --build-dir /tmp/llm-train-build examples/tensor/llm-train.sc -o llm-train
// Run:
//   llm-train <model_in.bin> <model_out.bin> [tokens.bin|-] [steps] [B] [T] [lr]
//   llm-train eval <model.bin> <tokens.bin> [B] [T]
//   llm-train generate <model.bin> <tokenizer.bin> <prompt> [max_new_tokens]

use fs = include(std/fs.craft);
use io = include(std/io.craft);
use math = include(std/math.craft);
use num = include(std/num.craft);
use os = include(std/os.craft);
use rw = include(std/rw.craft);
use text = include(std/str.craft);
use vlib = include(std/vec.craft);
use tk = include("tokenizer.sc");

struct GPT2Config {
    max_seq_len: usize,
    vocab_size: usize,
    num_layers: usize,
    num_heads: usize,
    channels: usize,
    padded_vocab_size: usize,
}

struct Params {
    wte: vlib.Vec(f32),
    wpe: vlib.Vec(f32),
    ln1w: vlib.Vec(f32),
    ln1b: vlib.Vec(f32),
    qkvw: vlib.Vec(f32),
    qkvb: vlib.Vec(f32),
    attprojw: vlib.Vec(f32),
    attprojb: vlib.Vec(f32),
    ln2w: vlib.Vec(f32),
    ln2b: vlib.Vec(f32),
    fcw: vlib.Vec(f32),
    fcb: vlib.Vec(f32),
    fcprojw: vlib.Vec(f32),
    fcprojb: vlib.Vec(f32),
    lnfw: vlib.Vec(f32),
    lnfb: vlib.Vec(f32),
}

struct Model {
    cfg: GPT2Config,
    p: Params,
}

// Activations cached between forward and backward (llm.c ActivationTensors,
// minus mean/rstd/preatt: backward recomputes those or uses only att).
struct Acts {
    encoded: vlib.Vec(f32),
    ln1: vlib.Vec(f32),
    qkv: vlib.Vec(f32),
    atty: vlib.Vec(f32),
    att: vlib.Vec(f32),
    attproj: vlib.Vec(f32),
    residual2: vlib.Vec(f32),
    ln2: vlib.Vec(f32),
    fch: vlib.Vec(f32),
    fch_gelu: vlib.Vec(f32),
    fcproj: vlib.Vec(f32),
    residual3: vlib.Vec(f32),
    lnf: vlib.Vec(f32),
    logits: vlib.Vec(f32),
    probs: vlib.Vec(f32),
    losses: vlib.Vec(f32),
}

// Scratch gradients for activations. Only the buffers that carry information
// between backward stages are persistent.
struct GradActs {
    encoded: vlib.Vec(f32),
    ln1: vlib.Vec(f32),
    qkv: vlib.Vec(f32),
    atty: vlib.Vec(f32),
    attproj: vlib.Vec(f32),
    residual2: vlib.Vec(f32),
    ln2: vlib.Vec(f32),
    fch: vlib.Vec(f32),
    fch_gelu: vlib.Vec(f32),
    fcproj: vlib.Vec(f32),
    residual3: vlib.Vec(f32),
    lnf: vlib.Vec(f32),
    logits: vlib.Vec(f32),
}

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


// ----------------------------------------------------------------------------
// Checkpoint writing and token loading

fn put_u32le(buf: ^[]u8, off: usize, v: u32) -> void {
    buf[off] = (v & 0xFF) as u8;
    buf[off + 1] = ((v >> 8) & 0xFF) as u8;
    buf[off + 2] = ((v >> 16) & 0xFF) as u8;
    buf[off + 3] = ((v >> 24) & 0xFF) as u8;
}

fn write_f32_vec(file: ^fs.File, data: []f32, chunk: ^[]u8) -> void {
    const cap: usize = chunk.len / 4;
    var off: usize = 0;
    while off < data.len {
        var cnt: usize = data.len - off;
        if cnt > cap { cnt = cap; }
        var j: usize = 0;
        while j < cnt {
            put_u32le(chunk, j * 4, math.to_bitsf(data[off + j]));
            j = j + 1;
        }
        match rw.write_all(file, chunk[0..cnt * 4]) {
            Ok(_) => { }
            Err(_) => { trap("llm-train: model write failed"); }
        }
        off = off + cnt;
    }
}

fn save_model(path: str, m: ref(Model)) -> void {
    const cfg: GPT2Config = m.cfg;
    var file: fs.File = match fs.File.create(path) {
        Ok(f) => { f }
        Err(_) => { trap("llm-train: cannot create output model"); }
    };
    var hdr: [1024]u8 = [0, ..];
    put_u32le(^hdr[..], 0, 20240326);
    put_u32le(^hdr[..], 4, 3);
    put_u32le(^hdr[..], 8, cfg.max_seq_len as u32);
    put_u32le(^hdr[..], 12, cfg.vocab_size as u32);
    put_u32le(^hdr[..], 16, cfg.num_layers as u32);
    put_u32le(^hdr[..], 20, cfg.num_heads as u32);
    put_u32le(^hdr[..], 24, cfg.channels as u32);
    put_u32le(^hdr[..], 28, cfg.padded_vocab_size as u32);
    match rw.write_all(^file, hdr[..]) {
        Ok(_) => { }
        Err(_) => { trap("llm-train: model header write failed"); }
    }
    var chunk: [65536]u8 = [0, ..];
    write_f32_vec(^file, m.p.wte[..], ^chunk[..]);
    write_f32_vec(^file, m.p.wpe[..], ^chunk[..]);
    write_f32_vec(^file, m.p.ln1w[..], ^chunk[..]);
    write_f32_vec(^file, m.p.ln1b[..], ^chunk[..]);
    write_f32_vec(^file, m.p.qkvw[..], ^chunk[..]);
    write_f32_vec(^file, m.p.qkvb[..], ^chunk[..]);
    write_f32_vec(^file, m.p.attprojw[..], ^chunk[..]);
    write_f32_vec(^file, m.p.attprojb[..], ^chunk[..]);
    write_f32_vec(^file, m.p.ln2w[..], ^chunk[..]);
    write_f32_vec(^file, m.p.ln2b[..], ^chunk[..]);
    write_f32_vec(^file, m.p.fcw[..], ^chunk[..]);
    write_f32_vec(^file, m.p.fcb[..], ^chunk[..]);
    write_f32_vec(^file, m.p.fcprojw[..], ^chunk[..]);
    write_f32_vec(^file, m.p.fcprojb[..], ^chunk[..]);
    write_f32_vec(^file, m.p.lnfw[..], ^chunk[..]);
    write_f32_vec(^file, m.p.lnfb[..], ^chunk[..]);
    match file.flush() {
        Ok(_) => { }
        Err(_) => { trap("llm-train: model flush failed"); }
    }
}

fn load_tokens(path: str, V: usize, need: usize) -> vlib.Vec(u32) {
    var out: vlib.Vec(u32) = vlib.Vec(u32).with_capacity(need + 16);
    if path.len == 0 || path == "-" {
        // Deterministic pseudo-random synthetic token stream.
        var i: usize = 0;
        while i < need + 16 {
            const x: u64 = ((i as u64) * 6364136223846793005 + 1442695040888963407) >> 33;
            out.push((x % (V as u64)) as u32);
            i = i + 1;
        }
        return out;
    }
    const bytes: vlib.Vec(u8) = match io.read_file_bytes(path) {
        Ok(v) => { v }
        Err(_) => { trap("llm-train: cannot read tokens file"); }
    };
    if bytes.len() < 1024 { trap("llm-train: tokens file too small"); }
    const raw: []u8 = bytes[..];
    if read_u32le(raw, 0) != 20240520 { trap("llm-train: bad tokens magic"); }
    if read_u32le(raw, 4) != 1 { trap("llm-train: bad tokens version"); }
    const ntok: usize = read_u32le(raw, 8) as usize;
    if ntok == 0 || bytes.len() < 1024 + ntok * 2 {
        trap("llm-train: truncated tokens file");
    }
    var i: usize = 0;
    while i < ntok {
        const off: usize = 1024 + i * 2;
        const tok: u32 = (raw[off] as u32) | ((raw[off + 1] as u32) << 8);
        if tok >= (V as u32) { trap("llm-train: token out of vocab"); }
        out.push(tok);
        i = i + 1;
    }
    return out;
}

fn fill_batch(tokens: []u32, inputs: ^[]u32, targets: ^[]u32, tok_off: usize) -> void {
    const n: usize = tokens.len;
    const BT: usize = inputs.len;
    var i: usize = 0;
    while i < BT {
        const ix: usize = (tok_off + i) % n;
        const ix2: usize = (tok_off + i + 1) % n;
        inputs[i] = tokens[ix];
        targets[i] = tokens[ix2];
        i = i + 1;
    }
}

// ----------------------------------------------------------------------------
// Allocation and zeroing

fn alloc_params_like(cfg: GPT2Config) -> Params {
    const C: usize = cfg.channels;
    const L: usize = cfg.num_layers;
    const Vp: usize = cfg.padded_vocab_size;
    const maxT: usize = cfg.max_seq_len;
    return Params {
        wte: zeros_f32(Vp * C),
        wpe: zeros_f32(maxT * C),
        ln1w: zeros_f32(L * C),
        ln1b: zeros_f32(L * C),
        qkvw: zeros_f32(L * (3 * C) * C),
        qkvb: zeros_f32(L * (3 * C)),
        attprojw: zeros_f32(L * C * C),
        attprojb: zeros_f32(L * C),
        ln2w: zeros_f32(L * C),
        ln2b: zeros_f32(L * C),
        fcw: zeros_f32(L * (4 * C) * C),
        fcb: zeros_f32(L * (4 * C)),
        fcprojw: zeros_f32(L * C * (4 * C)),
        fcprojb: zeros_f32(L * C),
        lnfw: zeros_f32(C),
        lnfb: zeros_f32(C),
    };
}

fn alloc_acts(cfg: GPT2Config, B: usize, T: usize) -> Acts {
    const C: usize = cfg.channels;
    const L: usize = cfg.num_layers;
    const NH: usize = cfg.num_heads;
    const Vp: usize = cfg.padded_vocab_size;
    const BT: usize = B * T;
    const BTC: usize = BT * C;
    const BT3C: usize = BT * (3 * C);
    const BT4C: usize = BT * (4 * C);
    const ATT: usize = B * NH * T * T;
    return Acts {
        encoded: zeros_f32(BTC),
        ln1: zeros_f32(L * BTC),
        qkv: zeros_f32(L * BT3C),
        atty: zeros_f32(L * BTC),
        att: zeros_f32(L * ATT),
        attproj: zeros_f32(L * BTC),
        residual2: zeros_f32(L * BTC),
        ln2: zeros_f32(L * BTC),
        fch: zeros_f32(L * BT4C),
        fch_gelu: zeros_f32(L * BT4C),
        fcproj: zeros_f32(L * BTC),
        residual3: zeros_f32(L * BTC),
        lnf: zeros_f32(BTC),
        logits: zeros_f32(BT * Vp),
        probs: zeros_f32(BT * Vp),
        losses: zeros_f32(BT),
    };
}

fn alloc_gradacts(cfg: GPT2Config, B: usize, T: usize) -> GradActs {
    const C: usize = cfg.channels;
    const L: usize = cfg.num_layers;
    const Vp: usize = cfg.padded_vocab_size;
    const BT: usize = B * T;
    const BTC: usize = BT * C;
    const BT3C: usize = BT * (3 * C);
    const BT4C: usize = BT * (4 * C);
    return GradActs {
        encoded: zeros_f32(BTC),
        ln1: zeros_f32(L * BTC),
        qkv: zeros_f32(L * BT3C),
        atty: zeros_f32(L * BTC),
        attproj: zeros_f32(L * BTC),
        residual2: zeros_f32(L * BTC),
        ln2: zeros_f32(L * BTC),
        fch: zeros_f32(L * BT4C),
        fch_gelu: zeros_f32(L * BT4C),
        fcproj: zeros_f32(L * BTC),
        residual3: zeros_f32(L * BTC),
        lnf: zeros_f32(BTC),
        logits: zeros_f32(BT * Vp),
    };
}

fn slice_zero(dst: ^[]f32) -> void {
    var i: usize = 0;
    while i < dst.len {
        dst[i] = 0.0;
        i = i + 1;
    }
}

fn params_zero(var p: mut(Params)) -> void {
    slice_zero(^p.wte[..]);
    slice_zero(^p.wpe[..]);
    slice_zero(^p.ln1w[..]);
    slice_zero(^p.ln1b[..]);
    slice_zero(^p.qkvw[..]);
    slice_zero(^p.qkvb[..]);
    slice_zero(^p.attprojw[..]);
    slice_zero(^p.attprojb[..]);
    slice_zero(^p.ln2w[..]);
    slice_zero(^p.ln2b[..]);
    slice_zero(^p.fcw[..]);
    slice_zero(^p.fcb[..]);
    slice_zero(^p.fcprojw[..]);
    slice_zero(^p.fcprojb[..]);
    slice_zero(^p.lnfw[..]);
    slice_zero(^p.lnfb[..]);
}

fn gradacts_zero(var d: mut(GradActs)) -> void {
    slice_zero(^d.encoded[..]);
    slice_zero(^d.ln1[..]);
    slice_zero(^d.qkv[..]);
    slice_zero(^d.atty[..]);
    slice_zero(^d.attproj[..]);
    slice_zero(^d.residual2[..]);
    slice_zero(^d.ln2[..]);
    slice_zero(^d.fch[..]);
    slice_zero(^d.fch_gelu[..]);
    slice_zero(^d.fcproj[..]);
    slice_zero(^d.residual3[..]);
    slice_zero(^d.lnf[..]);
    slice_zero(^d.logits[..]);
}

// ----------------------------------------------------------------------------
// Forward-pass kernels (same math and accumulation order as refs/llm.c)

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


// ----------------------------------------------------------------------------
// Complete forward pass with backend caches

fn gpt2_forward(m: ref(Model), var act: mut(Acts), tokens: []u32, B: usize, T: usize) -> void {
    const cfg: GPT2Config = m.cfg;
    const C: usize = cfg.channels;
    const L: usize = cfg.num_layers;
    const NH: usize = cfg.num_heads;
    const V: usize = cfg.vocab_size;
    const Vp: usize = cfg.padded_vocab_size;
    const BT: usize = B * T;
    const BTC: usize = BT * C;
    const BT3C: usize = BT * (3 * C);
    const BT4C: usize = BT * (4 * C);
    const ATT: usize = B * NH * T * T;

    encoder_forward(^act.encoded[..], tokens, m.p.wte[..], m.p.wpe[..], B, T, C, V);

    var l: usize = 0;
    while l < L {
        const a_off: usize = l * BTC;
        const q_off: usize = l * BT3C;
        const f_off: usize = l * BT4C;
        const att_off: usize = l * ATT;
        const c_off: usize = l * C;
        const c3_off: usize = l * (3 * C);
        const c4_off: usize = l * (4 * C);
        const c3c_off: usize = l * (3 * C) * C;
        const cc_off: usize = l * C * C;
        const c4c_off: usize = l * (4 * C) * C;
        const cc4_off: usize = l * C * (4 * C);

        var residual: []f32 = act.encoded[..];
        if l > 0 {
            const prev: usize = (l - 1) * BTC;
            residual = act.residual3[prev..prev + BTC];
        }

        layernorm_forward(^act.ln1[a_off..a_off + BTC], residual,
                          m.p.ln1w[c_off..c_off + C], m.p.ln1b[c_off..c_off + C], B, T, C);
        matmul_forward(^act.qkv[q_off..q_off + BT3C], act.ln1[a_off..a_off + BTC],
                       m.p.qkvw[c3c_off..c3c_off + (3 * C) * C],
                       m.p.qkvb[c3_off..c3_off + 3 * C], true, B, T, C, 3 * C);
        attention_forward(^act.atty[a_off..a_off + BTC], ^act.att[att_off..att_off + ATT],
                          act.qkv[q_off..q_off + BT3C], B, T, C, NH);
        matmul_forward(^act.attproj[a_off..a_off + BTC], act.atty[a_off..a_off + BTC],
                       m.p.attprojw[cc_off..cc_off + C * C],
                       m.p.attprojb[c_off..c_off + C], true, B, T, C, C);
        residual_forward(^act.residual2[a_off..a_off + BTC], residual,
                         act.attproj[a_off..a_off + BTC], BTC);
        layernorm_forward(^act.ln2[a_off..a_off + BTC], act.residual2[a_off..a_off + BTC],
                          m.p.ln2w[c_off..c_off + C], m.p.ln2b[c_off..c_off + C], B, T, C);
        matmul_forward(^act.fch[f_off..f_off + BT4C], act.ln2[a_off..a_off + BTC],
                       m.p.fcw[c4c_off..c4c_off + (4 * C) * C],
                       m.p.fcb[c4_off..c4_off + 4 * C], true, B, T, C, 4 * C);
        gelu_forward(^act.fch_gelu[f_off..f_off + BT4C], act.fch[f_off..f_off + BT4C], BT4C);
        matmul_forward(^act.fcproj[a_off..a_off + BTC], act.fch_gelu[f_off..f_off + BT4C],
                       m.p.fcprojw[cc4_off..cc4_off + C * (4 * C)],
                       m.p.fcprojb[c_off..c_off + C], true, B, T, 4 * C, C);
        residual_forward(^act.residual3[a_off..a_off + BTC], act.residual2[a_off..a_off + BTC],
                         act.fcproj[a_off..a_off + BTC], BTC);
        l = l + 1;
    }

    const last_off: usize = (L - 1) * BTC;
    layernorm_forward(^act.lnf[..], act.residual3[last_off..last_off + BTC],
                      m.p.lnfw[..], m.p.lnfb[..], B, T, C);
    matmul_forward(^act.logits[..], act.lnf[..], m.p.wte[..], m.p.lnfw[..], false, B, T, C, Vp);
    softmax_forward(^act.probs[..], act.logits[..], B, T, V, Vp);
}

// ----------------------------------------------------------------------------
// Backward-pass kernels (ported from refs/llm.c/train_gpt2.c)

fn axpy(dst: ^[]f32, src: []f32, dst_off: usize, src_off: usize, n: usize, a: f32) -> void {
    var z: vec(f32, 8);
    const av: vec(f32, 8) = z.splat(a);
    var i: usize = 0;
    while i + 8 <= n {
        const sv: vec(f32, 8) = z.load(src, src_off + i);
        const dv: vec(f32, 8) = z.load(dst, dst_off + i);
        vec_store(z, dst, dst_off + i, dv + av * sv);
        i = i + 8;
    }
    while i < n {
        dst[dst_off + i] = dst[dst_off + i] + a * src[src_off + i];
        i = i + 1;
    }
}

fn encoder_backward(dwte: ^[]f32, dwpe: ^[]f32, dout: []f32, inp: []u32,
                    B: usize, T: usize, C: usize) -> void {
    var b: usize = 0;
    while b < B {
        var t: usize = 0;
        while t < T {
            const dout_bt: usize = (b * T + t) * C;
            const ix: usize = inp[b * T + t] as usize;
            const dwte_ix: usize = ix * C;
            const dwpe_t: usize = t * C;
            var i: usize = 0;
            while i < C {
                const d: f32 = dout[dout_bt + i];
                dwte[dwte_ix + i] = dwte[dwte_ix + i] + d;
                dwpe[dwpe_t + i] = dwpe[dwpe_t + i] + d;
                i = i + 1;
            }
            t = t + 1;
        }
        b = b + 1;
    }
}

fn layernorm_backward(dinp: ^[]f32, dweight: ^[]f32, dbias: ^[]f32,
                      dout: []f32, inp: []f32, weight: []f32,
                      B: usize, T: usize, C: usize) -> void {
    const eps: f32 = 1e-5;
    const inv_c: f32 = 1.0 / (C as f32);
    var b: usize = 0;
    while b < B {
        var t: usize = 0;
        while t < T {
            const base: usize = (b * T + t) * C;
            // recompute mean and rstd (identical to the forward pass)
            var m: f32 = 0.0;
            var i: usize = 0;
            while i < C {
                m = m + inp[base + i];
                i = i + 1;
            }
            m = m * inv_c;
            var v: f32 = 0.0;
            i = 0;
            while i < C {
                const xs: f32 = inp[base + i] - m;
                v = v + xs * xs;
                i = i + 1;
            }
            v = v * inv_c;
            const rstd: f32 = 1.0 / math.sqrtf(v + eps);

            var dnorm_mean: f32 = 0.0;
            var dnorm_norm_mean: f32 = 0.0;
            i = 0;
            while i < C {
                const norm: f32 = (inp[base + i] - m) * rstd;
                const dnorm: f32 = weight[i] * dout[base + i];
                dnorm_mean = dnorm_mean + dnorm;
                dnorm_norm_mean = dnorm_norm_mean + dnorm * norm;
                i = i + 1;
            }
            dnorm_mean = dnorm_mean * inv_c;
            dnorm_norm_mean = dnorm_norm_mean * inv_c;

            i = 0;
            while i < C {
                const norm: f32 = (inp[base + i] - m) * rstd;
                const dnorm: f32 = weight[i] * dout[base + i];
                dbias[i] = dbias[i] + dout[base + i];
                dweight[i] = dweight[i] + norm * dout[base + i];
                var dv: f32 = dnorm - dnorm_mean - norm * dnorm_norm_mean;
                dv = dv * rstd;
                dinp[base + i] = dinp[base + i] + dv;
                i = i + 1;
            }
            t = t + 1;
        }
        b = b + 1;
    }
}

fn matmul_backward(dinp: ^[]f32, dweight: ^[]f32, dbias: ^[]f32,
                   dout: []f32, inp: []f32, weight: []f32, has_bias: bool,
                   B: usize, T: usize, C: usize, OC: usize) -> void {
    const BT: usize = B * T;
    // dinp
    var bt: usize = 0;
    while bt < BT {
        var o: usize = 0;
        while o < OC {
            const d: f32 = dout[bt * OC + o];
            if d != 0.0 {
                axpy(dinp, weight, bt * C, o * C, C, d);
            }
            o = o + 1;
        }
        bt = bt + 1;
    }
    // dweight and dbias
    var o: usize = 0;
    while o < OC {
        bt = 0;
        while bt < BT {
            const d: f32 = dout[bt * OC + o];
            if d != 0.0 {
                if has_bias {
                    dbias[o] = dbias[o] + d;
                }
                axpy(dweight, inp, o * C, bt * C, C, d);
            }
            bt = bt + 1;
        }
        o = o + 1;
    }
}

fn gelu_backward(dinp: ^[]f32, inp: []f32, dout: []f32, N: usize) -> void {
    const c: f32 = 0.044715;
    const s: f32 = 0.7978845608028654;
    var i: usize = 0;
    while i < N {
        const x: f32 = inp[i];
        const u: f32 = s * (x + c * x * x * x);
        const t: f32 = math.tanhf(u);
        const du: f32 = s * (1.0 + 3.0 * c * x * x);
        const d: f32 = 0.5 * (1.0 + t) + 0.5 * x * (1.0 - t * t) * du;
        dinp[i] = dinp[i] + dout[i] * d;
        i = i + 1;
    }
}

fn residual_backward(dinp1: ^[]f32, dinp2: ^[]f32, dout: []f32, N: usize) -> void {
    var i: usize = 0;
    while i < N {
        const d: f32 = dout[i];
        dinp1[i] = dinp1[i] + d;
        dinp2[i] = dinp2[i] + d;
        i = i + 1;
    }
}

fn attention_backward(dinp: ^[]f32, dout: []f32, inp: []f32, att: []f32,
                      B: usize, T: usize, C: usize, NH: usize) -> void {
    const C3: usize = C * 3;
    const hs: usize = C / NH;
    const scale: f32 = 1.0 / math.sqrtf(hs as f32);
    var datt_row: vlib.Vec(f32) = zeros_f32(T);
    var b: usize = 0;
    while b < B {
        var t: usize = 0;
        while t < T {
            var h: usize = 0;
            while h < NH {
                const a_base: usize = b * NH * T * T + h * T * T + t * T;
                const dbase: usize = b * T * C + t * C + h * hs;

                // pass 4 backward: dvalue and datt_row
                var t2: usize = 0;
                while t2 <= t {
                    const vbase: usize = b * T * C3 + t2 * C3 + h * hs + C * 2;
                    var acc: f32 = 0.0;
                    var i: usize = 0;
                    while i < hs {
                        const dv: f32 = dout[dbase + i];
                        acc = acc + inp[vbase + i] * dv;
                        dinp[vbase + i] = dinp[vbase + i] + att[a_base + t2] * dv;
                        i = i + 1;
                    }
                    datt_row[t2] = acc;
                    t2 = t2 + 1;
                }

                // softmax backward
                var dot: f32 = 0.0;
                var t3: usize = 0;
                while t3 <= t {
                    dot = dot + att[a_base + t3] * datt_row[t3];
                    t3 = t3 + 1;
                }
                const qbase: usize = b * T * C3 + t * C3 + h * hs;
                t2 = 0;
                while t2 <= t {
                    const dp: f32 = att[a_base + t2] * (datt_row[t2] - dot);
                    const kbase: usize = b * T * C3 + t2 * C3 + h * hs + C;
                    var i: usize = 0;
                    while i < hs {
                        dinp[qbase + i] = dinp[qbase + i] + inp[kbase + i] * dp * scale;
                        dinp[kbase + i] = dinp[kbase + i] + inp[qbase + i] * dp * scale;
                        i = i + 1;
                    }
                    t2 = t2 + 1;
                }
                h = h + 1;
            }
            t = t + 1;
        }
        b = b + 1;
    }
}

fn crossentropy_softmax_backward(dlogits: ^[]f32, probs: []f32, targets: []u32,
                                 B: usize, T: usize, V: usize, Vp: usize) -> void {
    const BT: usize = B * T;
    const dloss: f32 = 1.0 / (BT as f32);
    var bt: usize = 0;
    while bt < BT {
        const ix: usize = targets[bt] as usize;
        const base: usize = bt * Vp;
        var i: usize = 0;
        while i < V {
            var ind: f32 = 0.0;
            if i == ix { ind = 1.0; }
            dlogits[base + i] = dlogits[base + i] + (probs[base + i] - ind) * dloss;
            i = i + 1;
        }
        bt = bt + 1;
    }
}

// ----------------------------------------------------------------------------
// Full backward pass

fn gpt2_backward(m: ref(Model), acts: ref(Acts), var grads: mut(Params), var dacts: mut(GradActs),
                 inputs: []u32, targets: []u32, B: usize, T: usize) -> void {
    const cfg: GPT2Config = m.cfg;
    const C: usize = cfg.channels;
    const L: usize = cfg.num_layers;
    const NH: usize = cfg.num_heads;
    const V: usize = cfg.vocab_size;
    const Vp: usize = cfg.padded_vocab_size;
    const BT: usize = B * T;
    const BTC: usize = BT * C;
    const BT3C: usize = BT * (3 * C);
    const BT4C: usize = BT * (4 * C);
    const ATT: usize = B * NH * T * T;
    const C3: usize = 3 * C;
    const C4: usize = 4 * C;

    crossentropy_softmax_backward(^dacts.logits[..], acts.probs[..], targets, B, T, V, Vp);
    matmul_backward(^dacts.lnf[..], ^grads.wte[..], ^grads.lnfb[..],
                    dacts.logits[..], acts.lnf[..], m.p.wte[..], false, B, T, C, Vp);

    const last_off: usize = (L - 1) * BTC;
    layernorm_backward(^dacts.residual3[last_off..last_off + BTC],
                       ^grads.lnfw[..], ^grads.lnfb[..], dacts.lnf[..],
                       acts.residual3[last_off..last_off + BTC], m.p.lnfw[..], B, T, C);

    var l: usize = L;
    while l > 0 {
        l = l - 1;
        const a_off: usize = l * BTC;
        const q_off: usize = l * BT3C;
        const f_off: usize = l * BT4C;
        const att_off: usize = l * ATT;
        const c_off: usize = l * C;
        const c3_off: usize = l * C3;
        const c4_off: usize = l * C4;
        const c3c_off: usize = l * C3 * C;
        const cc_off: usize = l * C * C;
        const c4c_off: usize = l * C4 * C;
        const cc4_off: usize = l * C * C4;

        // residual3[l] = residual2[l] + fcproj[l]
        residual_backward(^dacts.residual2[a_off..a_off + BTC],
                          ^dacts.fcproj[a_off..a_off + BTC],
                          dacts.residual3[a_off..a_off + BTC], BTC);
        matmul_backward(^dacts.fch_gelu[f_off..f_off + BT4C],
                        ^grads.fcprojw[cc4_off..cc4_off + C * C4],
                        ^grads.fcprojb[c_off..c_off + C],
                        dacts.fcproj[a_off..a_off + BTC],
                        acts.fch_gelu[f_off..f_off + BT4C],
                        m.p.fcprojw[cc4_off..cc4_off + C * C4], true, B, T, C4, C);
        gelu_backward(^dacts.fch[f_off..f_off + BT4C], acts.fch[f_off..f_off + BT4C],
                      dacts.fch_gelu[f_off..f_off + BT4C], BT4C);
        matmul_backward(^dacts.ln2[a_off..a_off + BTC],
                        ^grads.fcw[c4c_off..c4c_off + C4 * C],
                        ^grads.fcb[c4_off..c4_off + C4],
                        dacts.fch[f_off..f_off + BT4C],
                        acts.ln2[a_off..a_off + BTC],
                        m.p.fcw[c4c_off..c4c_off + C4 * C], true, B, T, C, C4);
        layernorm_backward(^dacts.residual2[a_off..a_off + BTC],
                           ^grads.ln2w[c_off..c_off + C],
                           ^grads.ln2b[c_off..c_off + C],
                           dacts.ln2[a_off..a_off + BTC],
                           acts.residual2[a_off..a_off + BTC],
                           m.p.ln2w[c_off..c_off + C], B, T, C);

        // residual2[l] = residual_in + attproj[l]
        if l == 0 {
            residual_backward(^dacts.encoded[..], ^dacts.attproj[a_off..a_off + BTC],
                              dacts.residual2[a_off..a_off + BTC], BTC);
        } else {
            const prev: usize = (l - 1) * BTC;
            residual_backward(^dacts.residual3[prev..prev + BTC],
                              ^dacts.attproj[a_off..a_off + BTC],
                              dacts.residual2[a_off..a_off + BTC], BTC);
        }
        matmul_backward(^dacts.atty[a_off..a_off + BTC],
                        ^grads.attprojw[cc_off..cc_off + C * C],
                        ^grads.attprojb[c_off..c_off + C],
                        dacts.attproj[a_off..a_off + BTC],
                        acts.atty[a_off..a_off + BTC],
                        m.p.attprojw[cc_off..cc_off + C * C], true, B, T, C, C);
        attention_backward(^dacts.qkv[q_off..q_off + BT3C],
                           dacts.atty[a_off..a_off + BTC],
                           acts.qkv[q_off..q_off + BT3C],
                           acts.att[att_off..att_off + ATT], B, T, C, NH);
        matmul_backward(^dacts.ln1[a_off..a_off + BTC],
                        ^grads.qkvw[c3c_off..c3c_off + C3 * C],
                        ^grads.qkvb[c3_off..c3_off + C3],
                        dacts.qkv[q_off..q_off + BT3C],
                        acts.ln1[a_off..a_off + BTC],
                        m.p.qkvw[c3c_off..c3c_off + C3 * C], true, B, T, C, C3);
        if l == 0 {
            layernorm_backward(^dacts.encoded[..], ^grads.ln1w[c_off..c_off + C],
                               ^grads.ln1b[c_off..c_off + C],
                               dacts.ln1[a_off..a_off + BTC], acts.encoded[..],
                               m.p.ln1w[c_off..c_off + C], B, T, C);
        } else {
            const prev: usize = (l - 1) * BTC;
            layernorm_backward(^dacts.residual3[prev..prev + BTC],
                               ^grads.ln1w[c_off..c_off + C],
                               ^grads.ln1b[c_off..c_off + C],
                               dacts.ln1[a_off..a_off + BTC],
                               acts.residual3[prev..prev + BTC],
                               m.p.ln1w[c_off..c_off + C], B, T, C);
        }
    }
    encoder_backward(^grads.wte[..], ^grads.wpe[..], dacts.encoded[..], inputs, B, T, C);
}

// ----------------------------------------------------------------------------
// AdamW (same update as refs/llm.c/train_gpt2.c gpt2_update)

fn adamw_vec(p: ^[]f32, g: []f32, m: ^[]f32, v: ^[]f32,
             lr: f32, b1: f32, b2: f32, eps: f32, wd: f32, step: usize) -> void {
    const b1t: f32 = math.powf(b1, step as f32);
    const b2t: f32 = math.powf(b2, step as f32);
    var i: usize = 0;
    while i < p.len {
        const gi: f32 = g[i];
        const mi: f32 = b1 * m[i] + (1.0 - b1) * gi;
        const vi: f32 = b2 * v[i] + (1.0 - b2) * gi * gi;
        m[i] = mi;
        v[i] = vi;
        const mhat: f32 = mi / (1.0 - b1t);
        const vhat: f32 = vi / (1.0 - b2t);
        const pi: f32 = p[i];
        p[i] = pi - lr * (mhat / (math.sqrtf(vhat) + eps) + wd * pi);
        i = i + 1;
    }
}

fn params_update(var p: mut(Params), g: ref(Params), var m: mut(Params), var v: mut(Params),
                 lr: f32, b1: f32, b2: f32, eps: f32, wd: f32, step: usize) -> void {
    adamw_vec(^p.wte[..], g.wte[..], ^m.wte[..], ^v.wte[..], lr, b1, b2, eps, wd, step);
    adamw_vec(^p.wpe[..], g.wpe[..], ^m.wpe[..], ^v.wpe[..], lr, b1, b2, eps, wd, step);
    adamw_vec(^p.ln1w[..], g.ln1w[..], ^m.ln1w[..], ^v.ln1w[..], lr, b1, b2, eps, wd, step);
    adamw_vec(^p.ln1b[..], g.ln1b[..], ^m.ln1b[..], ^v.ln1b[..], lr, b1, b2, eps, wd, step);
    adamw_vec(^p.qkvw[..], g.qkvw[..], ^m.qkvw[..], ^v.qkvw[..], lr, b1, b2, eps, wd, step);
    adamw_vec(^p.qkvb[..], g.qkvb[..], ^m.qkvb[..], ^v.qkvb[..], lr, b1, b2, eps, wd, step);
    adamw_vec(^p.attprojw[..], g.attprojw[..], ^m.attprojw[..], ^v.attprojw[..], lr, b1, b2, eps, wd, step);
    adamw_vec(^p.attprojb[..], g.attprojb[..], ^m.attprojb[..], ^v.attprojb[..], lr, b1, b2, eps, wd, step);
    adamw_vec(^p.ln2w[..], g.ln2w[..], ^m.ln2w[..], ^v.ln2w[..], lr, b1, b2, eps, wd, step);
    adamw_vec(^p.ln2b[..], g.ln2b[..], ^m.ln2b[..], ^v.ln2b[..], lr, b1, b2, eps, wd, step);
    adamw_vec(^p.fcw[..], g.fcw[..], ^m.fcw[..], ^v.fcw[..], lr, b1, b2, eps, wd, step);
    adamw_vec(^p.fcb[..], g.fcb[..], ^m.fcb[..], ^v.fcb[..], lr, b1, b2, eps, wd, step);
    adamw_vec(^p.fcprojw[..], g.fcprojw[..], ^m.fcprojw[..], ^v.fcprojw[..], lr, b1, b2, eps, wd, step);
    adamw_vec(^p.fcprojb[..], g.fcprojb[..], ^m.fcprojb[..], ^v.fcprojb[..], lr, b1, b2, eps, wd, step);
    adamw_vec(^p.lnfw[..], g.lnfw[..], ^m.lnfw[..], ^v.lnfw[..], lr, b1, b2, eps, wd, step);
    adamw_vec(^p.lnfb[..], g.lnfb[..], ^m.lnfb[..], ^v.lnfb[..], lr, b1, b2, eps, wd, step);
}

// ----------------------------------------------------------------------------
// Training driver

fn print_config(cfg: GPT2Config, nparams: usize) -> void {
    io.println("[GPT-2 train]");
    io.println("max_seq_len:", cfg.max_seq_len);
    io.println("vocab_size:", cfg.vocab_size);
    io.println("padded_vocab_size:", cfg.padded_vocab_size);
    io.println("num_layers:", cfg.num_layers);
    io.println("num_heads:", cfg.num_heads);
    io.println("channels:", cfg.channels);
    io.println("num_parameters:", nparams);
}

fn usage() -> void {
    io.println("usage: llm-train <model_in.bin> <model_out.bin> [tokens.bin|-] [steps] [B] [T] [lr]");
    io.println("       llm-train eval <model.bin> <tokens.bin> [B] [T]");
    io.println("       llm-train generate <model.bin> <tokenizer.bin> <prompt> [max_new]");
    io.println("  train defaults: tokens=- steps=40 B=4 T=64 lr=1e-4");
}

fn train(model_path: str, out_path: str, tokens_path: str,
         steps: usize, B: usize, T: usize, lr: f32) -> i32 {
    var model_file: fs.File = match fs.File.open(model_path) {
        Ok(f) => { f }
        Err(_) => { io.eprintln("llm-train: cannot open input model"); return 2; }
    };
    const cfg: GPT2Config = read_model_header(^model_file);
    print_config(cfg, param_count(cfg));
    if T == 0 || T > cfg.max_seq_len {
        io.eprintln("llm-train: T must be in 1..max_seq_len");
        return 2;
    }
    var chunk: [65536]u8;
    const params: Params = load_params(^model_file, cfg, ^chunk[..]);
    var model: Model = Model { cfg: cfg, p: params };
    const V: usize = cfg.vocab_size;
    const Vp: usize = cfg.padded_vocab_size;
    const BT: usize = B * T;

    const tokens: vlib.Vec(u32) = load_tokens(tokens_path, V, steps * BT + BT + 2);
    var inputs: vlib.Vec(u32) = filled_u32(BT, 0);
    var targets: vlib.Vec(u32) = filled_u32(BT, 0);

    var acts: Acts = alloc_acts(cfg, B, T);
    var dacts: GradActs = alloc_gradacts(cfg, B, T);
    var grads: Params = alloc_params_like(cfg);
    var mstate: Params = alloc_params_like(cfg);
    var vstate: Params = alloc_params_like(cfg);

    io.println("tokens:", tokens.len(), " B:", B, " T:", T, " steps:", steps, " lr:", lr);
    var step: usize = 0;
    while step < steps {
        const tok_off: usize = (step * BT) % tokens.len();
        fill_batch(tokens[..], ^inputs[..], ^targets[..], tok_off);
        gpt2_forward(&model, ^acts, inputs[..], B, T);
        const loss: f32 = crossentropy_mean(acts.probs[..], targets[..], B, T, V, Vp);
        params_zero(^grads);
        gradacts_zero(^dacts);
        gpt2_backward(&model, &acts, ^grads, ^dacts, inputs[..], targets[..], B, T);
        params_update(^model.p, &grads, ^mstate, ^vstate, lr, 0.9, 0.999, 1e-8, 0.0, step + 1);
        io.println("step", step, "train loss", loss);
        step = step + 1;
    }
    save_model(out_path, &model);
    io.println("saved", out_path);
    return 0;
}


fn print_token(t: ref(tk.Tokenizer), id: u32) -> void {
    const piece: str = t.decode(id);
    if piece.len == 0 { return; }
    if piece.len == 1 {
        const b: u8 = piece[0];
        if !(text.is_ascii_print(b) || text.is_ascii_space(b)) { return; }
    }
    io.print(piece);
}

fn cmd_generate(model_path: str, tok_path: str, prompt: str, max_new: usize) -> i32 {
    var model_file: fs.File = match fs.File.open(model_path) {
        Ok(f) => { f }
        Err(_) => { io.eprintln("llm-train: cannot open model"); return 2; }
    };
    const cfg: GPT2Config = read_model_header(^model_file);
    var chunk: [65536]u8;
    const params: Params = load_params(^model_file, cfg, ^chunk[..]);
    const model = Model { cfg: cfg, p: params };
    const t = tk.load(tok_path);
    const prompt_ids: vlib.Vec(u32) = t.encode(prompt);
    const plen: usize = prompt_ids.len();
    if max_new == 0 { return 0; }
    const T: usize = plen + max_new;
    if T > cfg.max_seq_len {
        io.eprintln("llm-train: prompt + max_new exceeds max_seq_len");
        return 2;
    }
    var tokens: vlib.Vec(u32) = filled_u32(T, t.eot_id());
    var i: usize = 0;
    while i < plen {
        tokens[i] = prompt_ids[i];
        i = i + 1;
    }
    var acts: Acts = alloc_acts(cfg, 1, T);
    const V: usize = cfg.vocab_size;
    const Vp: usize = cfg.padded_vocab_size;
    io.print(prompt);
    var step: usize = 0;
    while step < max_new {
        gpt2_forward(&model, ^acts, tokens[..], 1, T);
        const pos: usize = plen + step - 1;
        const base: usize = pos * Vp;
        var best: usize = 0;
        var bestv: f32 = acts.probs[base];
        var j: usize = 1;
        while j < V {
            const pv: f32 = acts.probs[base + j];
            if pv > bestv {
                bestv = pv;
                best = j;
            }
            j = j + 1;
        }
        tokens[plen + step] = best as u32;
        print_token(&t, best as u32);
        step = step + 1;
        if best as u32 == t.eot_id() { break; }
    }
    io.println("");
    return 0;
}

fn cmd_eval(model_path: str, tokens_path: str, B: usize, T: usize) -> i32 {
    var model_file: fs.File = match fs.File.open(model_path) {
        Ok(f) => { f }
        Err(_) => { io.eprintln("llm-train: cannot open model"); return 2; }
    };
    const cfg: GPT2Config = read_model_header(^model_file);
    if T == 0 || T > cfg.max_seq_len {
        io.eprintln("llm-train: T must be in 1..max_seq_len");
        return 2;
    }
    var chunk: [65536]u8;
    const params: Params = load_params(^model_file, cfg, ^chunk[..]);
    const model = Model { cfg: cfg, p: params };
    const V: usize = cfg.vocab_size;
    const Vp: usize = cfg.padded_vocab_size;
    const BT: usize = B * T;
    const tokens: vlib.Vec(u32) = load_tokens(tokens_path, V, BT + 2);
    if tokens.len() < BT + 1 {
        io.eprintln("llm-train: tokens file too short for one eval batch");
        return 2;
    }
    var inputs: vlib.Vec(u32) = filled_u32(BT, 0);
    var targets: vlib.Vec(u32) = filled_u32(BT, 0);
    var acts: Acts = alloc_acts(cfg, B, T);
    var win_off: usize = 0;
    var windows: usize = 0;
    var total: f32 = 0.0;
    while win_off + BT + 1 <= tokens.len() {
        fill_batch(tokens[..], ^inputs[..], ^targets[..], win_off);
        gpt2_forward(&model, ^acts, inputs[..], B, T);
        total = total + crossentropy_mean(acts.probs[..], targets[..], B, T, V, Vp);
        windows = windows + 1;
        win_off = win_off + BT;
    }
    if windows == 0 {
        io.eprintln("llm-train: no eval windows");
        return 2;
    }
    io.println("eval windows", windows, "avg loss", total / (windows as f32));
    return 0;
}

fn main() -> i32 {
    const args = os.args();
    if args.len() >= 2 {
        const sub: str = match args.get(1) { Some(s) => { s } None => { "" } };
        if sub == "generate" {
            if args.len() < 5 {
                usage();
                return 2;
            }
            const mp: str = match args.get(2) { Some(s) => { s } None => { return 2; } };
            const tp: str = match args.get(3) { Some(s) => { s } None => { return 2; } };
            const pr: str = match args.get(4) { Some(s) => { s } None => { return 2; } };
            var mx: usize = 16;
            if args.len() >= 6 {
                const sm: str = match args.get(5) { Some(s) => { s } None => { "" } };
                mx = match num.parse_usize(sm) { Ok(v) => { v } Err(_) => { usage(); return 2; } };
            }
            return cmd_generate(mp, tp, pr, mx);
        }
        if sub == "eval" {
            if args.len() < 4 {
                usage();
                return 2;
            }
            const mp: str = match args.get(2) { Some(s) => { s } None => { return 2; } };
            const tp: str = match args.get(3) { Some(s) => { s } None => { return 2; } };
            var B: usize = 1;
            var T: usize = 32;
            if args.len() >= 5 {
                const s: str = match args.get(4) { Some(v) => { v } None => { "" } };
                B = match num.parse_usize(s) { Ok(v) => { v } Err(_) => { usage(); return 2; } };
            }
            if args.len() >= 6 {
                const s: str = match args.get(5) { Some(v) => { v } None => { "" } };
                T = match num.parse_usize(s) { Ok(v) => { v } Err(_) => { usage(); return 2; } };
            }
            return cmd_eval(mp, tp, B, T);
        }
    }
    if args.len() < 3 {
        usage();
        return 2;
    }
    const model_in: str = match args.get(1) { Some(s) => { s } None => { usage(); return 2; } };
    const model_out: str = match args.get(2) { Some(s) => { s } None => { usage(); return 2; } };
    var tokens_path: str = "-";
    var steps: usize = 40;
    var B: usize = 4;
    var T: usize = 64;
    var lr: f32 = 1e-4;
    if args.len() >= 4 {
        tokens_path = match args.get(3) { Some(s) => { s } None => { "-" } };
    }
    if args.len() >= 5 {
        const s: str = match args.get(4) { Some(v) => { v } None => { "" } };
        steps = match num.parse_usize(s) { Ok(v) => { v } Err(_) => { usage(); return 2; } };
    }
    if args.len() >= 6 {
        const s: str = match args.get(5) { Some(v) => { v } None => { "" } };
        B = match num.parse_usize(s) { Ok(v) => { v } Err(_) => { usage(); return 2; } };
    }
    if args.len() >= 7 {
        const s: str = match args.get(6) { Some(v) => { v } None => { "" } };
        T = match num.parse_usize(s) { Ok(v) => { v } Err(_) => { usage(); return 2; } };
    }
    if args.len() >= 8 {
        const s: str = match args.get(7) { Some(v) => { v } None => { "" } };
        lr = match num.parse_f32(s) { Ok(v) => { v } Err(_) => { usage(); return 2; } };
    }
    return train(model_in, model_out, tokens_path, steps, B, T, lr);
}
