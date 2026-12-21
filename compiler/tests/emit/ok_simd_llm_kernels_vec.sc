// q: Q202
// flags: --simd=vector_size --cc-flag=-O2
// Hot numerical kernels from examples/llm/llm.sc expressed with vec(f32, 8)
// checked load/store and float vector ops; each is compared with its scalar
// reference at -O2 in both SIMD lowerings.
pragma(inline)
fn vstore(z: vec(f32, 8), s: ^[]f32, i: usize, v: vec(f32, 8)) -> void {
    z.store(s, i, v);
}

fn test_sqrt(x: f32) -> f32 {
    if x <= 0.0 { return 0.0; }
    var g: f32 = x;
    var n: i32 = 0;
    while n < 12 {
        g = 0.5 * (g + x / g);
        n = n + 1;
    }
    return g;
}

fn test_tanh(x: f32) -> f32 {
    const x2: f32 = x * x;
    return x * (27.0 + x2) / (27.0 + 9.0 * x2);
}

fn gelu_vec(out: ^[]f32, inp: []f32, n: usize) -> void {
    const scale: f32 = test_sqrt((2.0 / 3.14159265358979323846) as f32);
    var z: vec(f32, 8);
    const cv: vec(f32, 8) = z.splat(0.044715);
    const sv: vec(f32, 8) = z.splat(scale);
    const zero_idx: usize = 0;
    var i: usize = 0;
    while i + 8 <= n {
        const x: vec(f32, 8) = z.load(inp, i);
        const cube: vec(f32, 8) = cv * x * x * x;
        const arg: vec(f32, 8) = sv * (x + cube);
        const xa: [8]f32 = x.to_array();
        const ta: [8]f32 = arg.to_array();
        var oa: [8]f32 = [..];
        var j: usize = 0;
        while j < 8 {
            oa[j] = 0.5 * xa[j] * (1.0 + test_tanh(ta[j]));
            j = j + 1;
        }
        const ovals: []f32 = oa[..];
        const ov: vec(f32, 8) = z.load(ovals, zero_idx);
        vstore(z, out, i, ov);
        i = i + 8;
    }
    while i < n {
        const x: f32 = inp[i];
        const cube: f32 = 0.044715 * x * x * x;
        out[i] = 0.5 * x * (1.0 + test_tanh(scale * (x + cube)));
        i = i + 1;
    }
}

fn residual_vec(out: ^[]f32, a: []f32, b: []f32, n: usize) -> void {
    var z: vec(f32, 8);
    var i: usize = 0;
    while i + 8 <= n {
        const av: vec(f32, 8) = z.load(a, i);
        const bv: vec(f32, 8) = z.load(b, i);
        vstore(z, out, i, av + bv);
        i = i + 8;
    }
    while i < n {
        out[i] = a[i] + b[i];
        i = i + 1;
    }
}

fn ln_vec(out: ^[]f32, inp: []f32, w: []f32, b: []f32, n: usize) -> void {
    const eps: f32 = 1e-5;
    const inv_n: f32 = 1.0 / (n as f32);
    var z: vec(f32, 8);
    var i: usize = 0;
    var macc: vec(f32, 8) = z.splat(0.0);
    while i + 8 <= n {
        macc = macc + z.load(inp, i);
        i = i + 8;
    }
    var m: f32 = macc.reduce_add();
    while i < n {
        m = m + inp[i];
        i = i + 1;
    }
    m = m * inv_n;
    const mv: vec(f32, 8) = z.splat(m);
    i = 0;
    var vacc: vec(f32, 8) = z.splat(0.0);
    while i + 8 <= n {
        const d: vec(f32, 8) = z.load(inp, i) - mv;
        vacc = vacc + d * d;
        i = i + 8;
    }
    var v: f32 = vacc.reduce_add();
    while i < n {
        const d: f32 = inp[i] - m;
        v = v + d * d;
        i = i + 1;
    }
    v = v * inv_n;
    const s: f32 = 1.0 / test_sqrt(v + eps);
    const sv: vec(f32, 8) = z.splat(s);
    i = 0;
    while i + 8 <= n {
        const xv: vec(f32, 8) = z.load(inp, i);
        const wv: vec(f32, 8) = z.load(w, i);
        const bv: vec(f32, 8) = z.load(b, i);
        const nv: vec(f32, 8) = sv * (xv - mv);
        vstore(z, out, i, nv * wv + bv);
        i = i + 8;
    }
    while i < n {
        const nv: f32 = s * (inp[i] - m);
        out[i] = nv * w[i] + b[i];
        i = i + 1;
    }
}

fn dot_vec(a: []f32, b: []f32, n: usize) -> f32 {
    var z: vec(f32, 8);
    var i: usize = 0;
    var acc: vec(f32, 8) = z.splat(0.0);
    while i + 8 <= n {
        const av: vec(f32, 8) = z.load(a, i);
        const bv: vec(f32, 8) = z.load(b, i);
        acc = acc + av * bv;
        i = i + 8;
    }
    var sum: f32 = acc.reduce_add();
    while i < n {
        sum = sum + a[i] * b[i];
        i = i + 1;
    }
    return sum;
}

fn weighted_vec(out: ^[]f32, weights: []f32, vals: []f32, rows: usize, n: usize) -> void {
    var z: vec(f32, 8);
    var i: usize = 0;
    while i + 8 <= n {
        var acc: vec(f32, 8) = z.splat(0.0);
        var t: usize = 0;
        while t < rows {
            const vbase: usize = t * n;
            const av: f32 = weights[t];
            acc = acc + z.splat(av) * z.load(vals, vbase + i);
            t = t + 1;
        }
        vstore(z, out, i, acc);
        i = i + 8;
    }
    while i < n {
        var accs: f32 = 0.0;
        var t: usize = 0;
        while t < rows {
            accs = accs + weights[t] * vals[t * n + i];
            t = t + 1;
        }
        out[i] = accs;
        i = i + 1;
    }
}

fn absf(x: f32) -> f32 {
    if x < 0.0 { return 0.0 - x; }
    return x;
}

fn main() -> i32 {
    const n: usize = 11;
    var inp: [16]f32 = [..];
    var inp2: [16]f32 = [..];
    var w: [16]f32 = [..];
    var b: [16]f32 = [..];
    var i: usize = 0;
    while i < n {
        inp[i] = ((i as f32) - 5.0) * 0.25;
        inp2[i] = ((i as f32) - 2.0) * 0.5;
        w[i] = 1.0 + (i as f32) * 0.125;
        b[i] = 0.25;
        i = i + 1;
    }
    const sin: []f32 = inp[..];
    const sin2: []f32 = inp2[..];
    const sw: []f32 = w[..];
    const sb: []f32 = b[..];

    var gout: [16]f32 = [..];
    gelu_vec(^gout[..], sin, n);
    var gmax: f32 = 0.0;
    i = 0;
    while i < n {
        const x: f32 = inp[i];
        const cube: f32 = 0.044715 * x * x * x;
        const scale: f32 = test_sqrt((2.0 / 3.14159265358979323846) as f32);
        const want: f32 = 0.5 * x * (1.0 + test_tanh(scale * (x + cube)));
        const d: f32 = absf(gout[i] - want);
        if d > gmax { gmax = d; }
        i = i + 1;
    }
    if gmax > 1e-6 { return 1; }

    var rout: [16]f32 = [..];
    residual_vec(^rout[..], sin, sin2, n);
    i = 0;
    while i < n {
        if rout[i] != inp[i] + inp2[i] { return 2; }
        i = i + 1;
    }

    var lout: [16]f32 = [..];
    ln_vec(^lout[..], sin, sw, sb, n);
    var m: f32 = 0.0;
    i = 0;
    while i < n { m = m + inp[i]; i = i + 1; }
    m = m / (n as f32);
    var v: f32 = 0.0;
    i = 0;
    while i < n { const d: f32 = inp[i] - m; v = v + d * d; i = i + 1; }
    v = v / (n as f32);
    const s: f32 = 1.0 / test_sqrt(v + 1e-5);
    var lmax: f32 = 0.0;
    i = 0;
    while i < n {
        const want: f32 = (s * (inp[i] - m)) * w[i] + b[i];
        const d: f32 = absf(lout[i] - want);
        if d > lmax { lmax = d; }
        i = i + 1;
    }
    if lmax > 1e-4 { return 3; }

    const got_dot: f32 = dot_vec(sin, sin2, n);
    var want_dot: f32 = 0.0;
    i = 0;
    while i < n { want_dot = want_dot + inp[i] * inp2[i]; i = i + 1; }
    if absf(got_dot - want_dot) > 1e-4 { return 4; }

    var wout: [16]f32 = [..];
    const rows: usize = 2;
    weighted_vec(^wout[..], sin, sin2, rows, 8);
    i = 0;
    while i < 8 {
        const want: f32 = inp[0] * inp2[i] + inp[1] * inp2[8 + i];
        if absf(wout[i] - want) > 1e-5 { return 5; }
        i = i + 1;
    }
    return 0;
}
