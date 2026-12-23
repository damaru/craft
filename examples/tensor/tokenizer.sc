// tokenizer.sc: GPT-2 tokenizer for the gpt2_tokenizer.bin format used by
// examples/llm (magic 20240328, version 2, vocab table of length-prefixed
// token byte strings).
//
// - decode/decode_all read the exact token table examples/llm uses.
// - encode maps text bytes to token ids by greedy longest-match over the same
//   vocabulary bytes (the .bin file stores only the decode table, no BPE merge
//   ranks; every multi-byte token in the table is still considered, so the
//   result decodes back to exactly the input bytes).

use io = include(std/io.craft);
use vec = include(std/vec.craft);

pub struct Tokenizer {
    offsets: vec.Vec(usize),
    lens: vec.Vec(u8),
    bytes: vec.Vec(u8),
    vocab_size: usize,
    eot_token: u32,
    bucket_off: [257]usize,
    order: vec.Vec(usize),
}

fn tok_u32le(buf: []u8, off: usize) -> u32 {
    const b0: u32 = buf[off] as u32;
    const b1: u32 = buf[off + 1] as u32;
    const b2: u32 = buf[off + 2] as u32;
    const b3: u32 = buf[off + 3] as u32;
    return (b0 | (b1 << 8)) | ((b2 << 16) | (b3 << 24));
}

pub fn load(path: str) -> Tokenizer {
    const bytes: vec.Vec(u8) = match io.read_file_bytes(path) {
        Ok(v) => { v }
        Err(_) => { trap("tokenizer: cannot read tokenizer file"); }
    };
    const flen: usize = bytes.len();
    if flen < 1024 {
        trap("tokenizer: file too short");
    }
    const raw: []u8 = bytes[..];
    if tok_u32le(raw, 0) != 20240328 {
        trap("tokenizer: bad magic");
    }
    const version: u32 = tok_u32le(raw, 4);
    const vocab_size: usize = tok_u32le(raw, 8) as usize;
    var eot_token: u32 = 0;
    if version == 1 {
        eot_token = 50256;
    } else if version == 2 {
        eot_token = tok_u32le(raw, 12);
    } else {
        trap("tokenizer: unsupported version");
    }
    if vocab_size == 0 || vocab_size > 1000000 {
        trap("tokenizer: unsupported vocab size");
    }

    var offsets: vec.Vec(usize) = vec.Vec(usize).with_capacity(vocab_size);
    var lens: vec.Vec(u8) = vec.Vec(u8).with_capacity(vocab_size);
    var pos: usize = 1024;
    var i: usize = 0;
    while i < vocab_size {
        if pos >= flen {
            trap("tokenizer: truncated table");
        }
        const tlen: usize = raw[pos] as usize;
        pos = pos + 1;
        if tlen == 0 || pos + tlen > flen {
            trap("tokenizer: invalid token length");
        }
        offsets.push(pos);
        lens.push(tlen as u8);
        pos = pos + tlen;
        i = i + 1;
    }

    // Bucket token ids by their first byte for fast greedy encoding.
    var counts: [256]usize = [0, ..];
    i = 0;
    while i < vocab_size {
        const off: usize = offsets[i];
        const first: usize = bytes[off] as usize;
        counts[first] = counts[first] + 1;
        i = i + 1;
    }
    var bo: [257]usize = [0, ..];
    var acc: usize = 0;
    var b: usize = 0;
    while b < 256 {
        bo[b] = acc;
        acc = acc + counts[b];
        b = b + 1;
    }
    bo[256] = acc;

    var fill: [256]usize = [0, ..];
    b = 0;
    while b < 256 {
        fill[b] = bo[b];
        b = b + 1;
    }
    var order: vec.Vec(usize) = vec.Vec(usize).with_capacity(vocab_size);
    i = 0;
    while i < vocab_size {
        order.push(0);
        i = i + 1;
    }
    i = 0;
    while i < vocab_size {
        const off: usize = offsets[i];
        const first: usize = bytes[off] as usize;
        const at: usize = fill[first];
        order[at] = i;
        fill[first] = at + 1;
        i = i + 1;
    }

    return Tokenizer {
        offsets: offsets,
        lens: lens,
        bytes: bytes,
        vocab_size: vocab_size,
        eot_token: eot_token,
        bucket_off: bo,
        order: order,
    };
}

pub fn Tokenizer.vocab(self: ref(Tokenizer)) -> usize {
    return self.vocab_size;
}

pub fn Tokenizer.eot_id(self: ref(Tokenizer)) -> u32 {
    return self.eot_token;
}

pub fn Tokenizer.decode(a: lifetime, self: ref(a, Tokenizer), id: u32) -> str(a) {
    const idx: usize = id as usize;
    if idx >= self.vocab_size {
        return "";
    }
    const off: usize = self.offsets[idx];
    const n: usize = self.lens[idx] as usize;
    const view: []u8 = self.bytes[off..off + n];
    return str.from_bytes(view);
}

// Append the raw bytes of each token to `out`.
pub fn Tokenizer.decode_into(self: ref(Tokenizer), tokens: []u32, out: ^vec.Vec(u8)) -> void {
    var i: usize = 0;
    while i < tokens.len {
        const idx: usize = tokens[i] as usize;
        if idx >= self.vocab_size {
            trap("tokenizer: token id out of range");
        }
        const off: usize = self.offsets[idx];
        const n: usize = self.lens[idx] as usize;
        var j: usize = 0;
        while j < n {
            out.push(self.bytes[off + j]);
            j = j + 1;
        }
        i = i + 1;
    }
}

pub fn Tokenizer.decode_bytes(self: ref(Tokenizer), tokens: []u32) -> vec.Vec(u8) {
    var out: vec.Vec(u8) = vec.Vec(u8).with_capacity(tokens.len + 1);
    self.decode_into(tokens, ^out);
    return out;
}

// Greedy longest-match encoding over the token table.
pub fn Tokenizer.encode(self: ref(Tokenizer), text: str) -> vec.Vec(u32) {
    var out: vec.Vec(u32) = vec.Vec(u32).with_capacity(text.len + 1);
    var i: usize = 0;
    while i < text.len {
        const b: u8 = text[i];
        const bucket: usize = b as usize;
        var best_id: usize = 0;
        var best_len: usize = 0;
        var k: usize = self.bucket_off[bucket];
        const end: usize = self.bucket_off[bucket + 1];
        while k < end {
            const tid: usize = self.order[k];
            const tlen: usize = self.lens[tid] as usize;
            if tlen > best_len && i + tlen <= text.len {
                const off: usize = self.offsets[tid];
                var j: usize = 0;
                var ok: bool = true;
                while j < tlen {
                    if text[i + j] != self.bytes[off + j] {
                        ok = false;
                        break;
                    }
                    j = j + 1;
                }
                if ok {
                    best_id = tid;
                    best_len = tlen;
                }
            }
            k = k + 1;
        }
        if best_len == 0 {
            trap("tokenizer: no matching token for byte");
        }
        out.push(best_id as u32);
        i = i + best_len;
    }
    return out;
}
