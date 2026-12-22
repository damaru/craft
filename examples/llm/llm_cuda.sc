// llm_cuda.sc: GPT-2 inference with CUDA compute, ported from
// refs/llm.c/train_gpt2.c.  The driver is safe SafeC; the CUDA backend lives
// in cuda_kernels.cu (compiled with nvcc) and is wrapped by cuda_model.sc.
// Weights and activations live on the GPU, decode uses a KV cache, and
// matmuls use cuBLAS.
//
// Build: sh examples/llm/build_cuda.sh
// Run:
//   llm_cuda generate <gpt2_124M.bin> <gpt2_tokenizer.bin> [num_tokens] [seed]

use fs = include(std/fs.sc);
use io = include(std/io.sc);
use num = include(std/num.sc);
use os = include(std/os.sc);
use rw = include(std/rw.sc);
use text = include(std/str.sc);
use vec = include(std/vec.sc);
use cuda = include("cuda_model.sc");

struct GPT2Config {
    max_seq_len: usize,
    vocab_size: usize,
    padded_vocab_size: usize,
    num_layers: usize,
    num_heads: usize,
    channels: usize,
}

struct Tokenizer {
    offsets: vec.Vec(usize),
    lens: vec.Vec(u8),
    bytes: vec.Vec(u8),
    vocab_size: usize,
    eot_token: u32,
}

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

fn read_u32le(buf: []u8, off: usize) -> u32 {
    const b0: u32 = buf[off] as u32;
    const b1: u32 = buf[off + 1] as u32;
    const b2: u32 = buf[off + 2] as u32;
    const b3: u32 = buf[off + 3] as u32;
    return (b0 | (b1 << 8)) | ((b2 << 16) | (b3 << 24));
}

fn read_exact_u8(file: ^fs.File, dst: ^[]u8) -> void {
    match rw.read_exact(file, dst) {
        Ok(_) => { }
        Err(_) => { trap("llm_cuda: read failed or unexpected end of file"); }
    }
}

fn parse_config(hdr: []u8) -> GPT2Config {
    if read_u32le(hdr, 0) != 20240326 {
        trap("llm_cuda: bad model file magic");
    }
    if read_u32le(hdr, 4) != 3 {
        trap("llm_cuda: unsupported model file version (expected fp32 version 3)");
    }
    const max_seq_len: usize = read_u32le(hdr, 8) as usize;
    const vocab_size: usize = read_u32le(hdr, 12) as usize;
    const num_layers: usize = read_u32le(hdr, 16) as usize;
    const num_heads: usize = read_u32le(hdr, 20) as usize;
    const channels: usize = read_u32le(hdr, 24) as usize;
    const padded_vocab_size: usize = read_u32le(hdr, 28) as usize;

    if max_seq_len == 0 || max_seq_len > 4096 {
        trap("llm_cuda: unsupported max_seq_len");
    }
    if vocab_size == 0 || vocab_size > 1000000 {
        trap("llm_cuda: unsupported vocab_size");
    }
    if padded_vocab_size < vocab_size || padded_vocab_size > 1000000 {
        trap("llm_cuda: unsupported padded_vocab_size");
    }
    if num_layers == 0 || num_layers > 256 {
        trap("llm_cuda: unsupported num_layers");
    }
    if num_heads == 0 || num_heads > 256 {
        trap("llm_cuda: unsupported num_heads");
    }
    if channels == 0 || channels > 16384 {
        trap("llm_cuda: unsupported channels");
    }
    if channels % num_heads != 0 {
        trap("llm_cuda: channels must be divisible by num_heads");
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
    total = total + (Vp * C);
    total = total + (maxT * C);
    total = total + (L * C);
    total = total + (L * C);
    total = total + (L * (3 * C) * C);
    total = total + (L * (3 * C));
    total = total + (L * C * C);
    total = total + (L * C);
    total = total + (L * C);
    total = total + (L * C);
    total = total + (L * (4 * C) * C);
    total = total + (L * (4 * C));
    total = total + (L * C * (4 * C));
    total = total + (L * C);
    total = total + C;
    total = total + C;
    return total;
}

fn read_model_header(file: ^fs.File) -> GPT2Config {
    var hdr: [1024]u8;
    read_exact_u8(file, ^hdr[..]);
    return parse_config(hdr[..]);
}

fn zeros_f32(n: usize) -> vec.Vec(f32) {
    var dst: vec.Vec(f32) = vec.Vec.with_capacity(n);
    var i: usize = 0;
    while i < n {
        dst.push(0.0);
        i = i + 1;
    }
    return dst;
}

fn load_tokenizer(path: str) -> Tokenizer {
    var bytes: vec.Vec(u8) = match io.read_file_bytes(path) {
        Ok(v) => { v }
        Err(_) => { trap("llm_cuda: cannot read tokenizer file"); }
    };
    const flen: usize = bytes.len();
    if flen < 1024 {
        trap("llm_cuda: tokenizer file too short");
    }
    const raw: []u8 = bytes[..];
    if read_u32le(raw, 0) != 20240328 {
        trap("llm_cuda: bad tokenizer file magic");
    }
    const version: u32 = read_u32le(raw, 4);
    const vocab_size: usize = read_u32le(raw, 8) as usize;
    var eot_token: u32 = 0;
    if version == 1 {
        eot_token = 50256;
    } else if version == 2 {
        eot_token = read_u32le(raw, 12);
    } else {
        trap("llm_cuda: unsupported tokenizer file version");
    }
    if vocab_size == 0 || vocab_size > 1000000 {
        trap("llm_cuda: unsupported tokenizer vocab size");
    }

    var offsets: vec.Vec(usize) = vec.Vec.with_capacity(vocab_size);
    var lens: vec.Vec(u8) = vec.Vec.with_capacity(vocab_size);
    var pos: usize = 1024;
    var i: usize = 0;
    while i < vocab_size {
        if pos >= flen {
            trap("llm_cuda: truncated tokenizer table");
        }
        const tlen: usize = raw[pos] as usize;
        pos = pos + 1;
        if tlen == 0 || pos + tlen > flen {
            trap("llm_cuda: invalid tokenizer token length");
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
    io.println("usage: llm_cuda generate <model.bin> <tokenizer.bin> [num_tokens] [seed]");
}

fn main() -> i32 {
    const args = os.args();
    if args.len() < 4 {
        usage();
        return 2;
    }
    const cmd: str = match args.get(1) { Some(s) => { s } None => { usage(); return 2; } };
    if cmd != "generate" {
        usage();
        return 2;
    }
    const model_path: str = match args.get(2) { Some(s) => { s } None => { usage(); return 2; } };
    const tok_path: str = match args.get(3) { Some(s) => { s } None => { usage(); return 2; } };
    var num_tokens: usize = 16;
    var seed: u64 = 1337;
    if args.len() >= 5 {
        const s_tok: str = match args.get(4) { Some(s) => { s } None => { "" } };
        num_tokens = match num.parse_usize(s_tok) {
            Ok(v) => { v }
            Err(_) => { usage(); return 2; }
        };
    }
    if args.len() >= 6 {
        const s_seed: str = match args.get(5) { Some(s) => { s } None => { "" } };
        seed = match num.parse_u64(s_seed) {
            Ok(v) => { v }
            Err(_) => { usage(); return 2; }
        };
    }
    if args.len() > 6 {
        usage();
        return 2;
    }
    return cmd_generate(model_path, tok_path, num_tokens, seed);
}

fn cmd_generate(model_path: str, tok_path: str, num_tokens: usize, seed: u64) -> i32 {
    var model_file: fs.File = match fs.File.open(model_path) {
        Ok(f) => { f }
        Err(_) => { io.eprintln("llm_cuda: cannot open model file"); return 2; }
    };
    const cfg: GPT2Config = read_model_header(^model_file);
    print_config(cfg, param_count(cfg));
    if num_tokens > cfg.max_seq_len {
        io.eprintln("llm_cuda: num_tokens exceeds max_seq_len");
        return 2;
    }
    const T_max: usize = if num_tokens == 0 { 1 } else { num_tokens };
    const V: usize = cfg.vocab_size;
    const Vp: usize = cfg.padded_vocab_size;

    const tok = load_tokenizer(tok_path);
    var cm: cuda.CudaModel = match cuda.CudaModel.open(
            model_path, cfg.max_seq_len, cfg.vocab_size, cfg.padded_vocab_size,
            cfg.num_layers, cfg.num_heads, cfg.channels, T_max) {
        Ok(m) => { m }
        Err(e) => {
            const es: text.String = text.String.format(&e);
            io.print("llm_cuda: model init failed rc=");
            io.eprintln(es.as_str());
            return 2;
        }
    };

    var probs: vec.Vec(f32) = zeros_f32(Vp);
    var rng = Rng.new(seed);
    io.println("generating:");
    io.println("---");
    var token: u32 = tok.eot_token;
    var step: usize = 0;
    while step < num_tokens {
        match cm.step(token, step, ^probs[..]) {
            Ok(_) => { }
            Err(e) => {
                const es: text.String = text.String.format(&e);
                io.print("llm_cuda: step failed rc=");
                io.eprintln(es.as_str());
                return 1;
            }
        }
        const coin: f32 = rng.next_f32();
        const next_id: u32 = sample_mult(probs[..], 0, V, coin) as u32;
        print_token(&tok, next_id);
        token = next_id;
        step = step + 1;
    }
    io.println("");
    io.println("---");
    return 0;
}
