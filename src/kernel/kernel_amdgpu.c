/* Amni-Core GPU Kernel Library — AMDGCN Compute Kernels
   Compiled with: clang -target amdgcn-amd-amdhsa -mcpu=gfx1030
   These run directly on AMD GPU Compute Units (RDNA2+) */

/* ---- Core System Kernel ---- */

__attribute__((amdgpu_kernel))
void kernel_main(int* output_buffer) {
    int idx = __builtin_amdgcn_workitem_id_x();
    output_buffer[idx] = 0x05; /* OS Initialized */
}

/* ---- Memory Operations ---- */

__attribute__((amdgpu_kernel))
void kernel_memcpy(unsigned char* dst, const unsigned char* src, unsigned int len) {
    int idx = __builtin_amdgcn_workitem_id_x()
            + __builtin_amdgcn_workgroup_id_x() * __builtin_amdgcn_workgroup_size_x();
    if ((unsigned int)idx < len) {
        dst[idx] = src[idx];
    }
}

__attribute__((amdgpu_kernel))
void kernel_memset(unsigned char* dst, unsigned char val, unsigned int len) {
    int idx = __builtin_amdgcn_workitem_id_x()
            + __builtin_amdgcn_workgroup_id_x() * __builtin_amdgcn_workgroup_size_x();
    if ((unsigned int)idx < len) {
        dst[idx] = val;
    }
}

__attribute__((amdgpu_kernel))
void kernel_memcmp(const unsigned char* a, const unsigned char* b,
                   unsigned int len, int* result) {
    int idx = __builtin_amdgcn_workitem_id_x()
            + __builtin_amdgcn_workgroup_id_x() * __builtin_amdgcn_workgroup_size_x();
    if ((unsigned int)idx < len) {
        if (a[idx] != b[idx]) {
            *result = 1; /* mismatch found */
        }
    }
}

/* ---- Parallel Reduction ---- */

__attribute__((amdgpu_kernel))
void kernel_reduce_sum(const int* input, int* partial_sums, unsigned int count) {
    int lid = __builtin_amdgcn_workitem_id_x();
    int gid = lid + __builtin_amdgcn_workgroup_id_x() * __builtin_amdgcn_workgroup_size_x();
    int group_id = __builtin_amdgcn_workgroup_id_x();

    /* Load element or zero if out of range */
    int val = ((unsigned int)gid < count) ? input[gid] : 0;

    /* Wavefront-level reduction using DPP (Data Parallel Primitives) */
    /* For sim: simple sequential add — real HW uses __builtin_amdgcn_ds_swizzle */
    /* Store per-workgroup partial sum */
    if (lid == 0) {
        int sum = 0;
        int wg_size = __builtin_amdgcn_workgroup_size_x();
        for (int i = 0; i < wg_size && (unsigned int)(group_id * wg_size + i) < count; i++) {
            sum += input[group_id * wg_size + i];
        }
        partial_sums[group_id] = sum;
    }
}

/* ---- Parallel Search (find value in array) ---- */

__attribute__((amdgpu_kernel))
void kernel_find(const int* haystack, unsigned int len, int needle, int* result) {
    int idx = __builtin_amdgcn_workitem_id_x()
            + __builtin_amdgcn_workgroup_id_x() * __builtin_amdgcn_workgroup_size_x();
    if ((unsigned int)idx < len) {
        if (haystack[idx] == needle) {
            *result = idx; /* first-writer-wins race is fine for "found any" */
        }
    }
}

/* ---- Crypto: XOR Cipher (GPU-accelerated) ---- */

__attribute__((amdgpu_kernel))
void kernel_xor_cipher(unsigned char* data, const unsigned char* key,
                       unsigned int data_len, unsigned int key_len) {
    int idx = __builtin_amdgcn_workitem_id_x()
            + __builtin_amdgcn_workgroup_id_x() * __builtin_amdgcn_workgroup_size_x();
    if ((unsigned int)idx < data_len) {
        data[idx] ^= key[idx % key_len];
    }
}

/* ---- Framebuffer: Clear to color ---- */

__attribute__((amdgpu_kernel))
void kernel_fb_clear(unsigned int* framebuffer, unsigned int pixel_count,
                     unsigned int color) {
    int idx = __builtin_amdgcn_workitem_id_x()
            + __builtin_amdgcn_workgroup_id_x() * __builtin_amdgcn_workgroup_size_x();
    if ((unsigned int)idx < pixel_count) {
        framebuffer[idx] = color;
    }
}

/* ---- Framebuffer: Alpha blend two layers ---- */

__attribute__((amdgpu_kernel))
void kernel_fb_blend(const unsigned int* src, unsigned int* dst,
                     unsigned int pixel_count, unsigned int alpha) {
    int idx = __builtin_amdgcn_workitem_id_x()
            + __builtin_amdgcn_workgroup_id_x() * __builtin_amdgcn_workgroup_size_x();
    if ((unsigned int)idx < pixel_count) {
        unsigned int s = src[idx];
        unsigned int d = dst[idx];
        unsigned int sr = (s >> 16) & 0xFF, sg = (s >> 8) & 0xFF, sb = s & 0xFF;
        unsigned int dr = (d >> 16) & 0xFF, dg = (d >> 8) & 0xFF, db = d & 0xFF;
        unsigned int inv = 255u - alpha;
        unsigned int or = (sr * alpha + dr * inv) / 255u;
        unsigned int og = (sg * alpha + dg * inv) / 255u;
        unsigned int ob = (sb * alpha + db * inv) / 255u;
        dst[idx] = (or << 16) | (og << 8) | ob;
    }
}

/* ──────── Visual Effects GPU Kernels ──────── */

/* ---- Horizontal blur pass (separable box blur) ---- */

__attribute__((amdgpu_kernel))
void kernel_blur_h(unsigned int* buf, unsigned int width, unsigned int height,
                   unsigned int radius) {
    int idx = __builtin_amdgcn_workitem_id_x()
            + __builtin_amdgcn_workgroup_id_x() * __builtin_amdgcn_workgroup_size_x();
    unsigned int total = width * height;
    if ((unsigned int)idx >= total) return;

    unsigned int y = (unsigned int)idx / width;
    unsigned int x = (unsigned int)idx % width;
    unsigned int sum_r = 0, sum_g = 0, sum_b = 0, count = 0;
    int k;
    int r = (int)radius;

    for (k = -r; k <= r; k++) {
        int sx = (int)x + k;
        if (sx < 0) sx = 0;
        if ((unsigned int)sx >= width) sx = (int)(width - 1);
        unsigned int p = buf[y * width + (unsigned int)sx];
        sum_r += (p >> 16) & 0xFF;
        sum_g += (p >> 8) & 0xFF;
        sum_b += p & 0xFF;
        count++;
    }

    if (count > 0) {
        unsigned int or_ = sum_r / count;
        unsigned int og = sum_g / count;
        unsigned int ob = sum_b / count;
        buf[idx] = 0xFF000000u | (or_ << 16) | (og << 8) | ob;
    }
}

/* ---- Vertical blur pass (separable box blur) ---- */

__attribute__((amdgpu_kernel))
void kernel_blur_v(unsigned int* buf, unsigned int width, unsigned int height,
                   unsigned int radius) {
    int idx = __builtin_amdgcn_workitem_id_x()
            + __builtin_amdgcn_workgroup_id_x() * __builtin_amdgcn_workgroup_size_x();
    unsigned int total = width * height;
    if ((unsigned int)idx >= total) return;

    unsigned int y = (unsigned int)idx / width;
    unsigned int x = (unsigned int)idx % width;
    unsigned int sum_r = 0, sum_g = 0, sum_b = 0, count = 0;
    int k;
    int r = (int)radius;

    for (k = -r; k <= r; k++) {
        int sy = (int)y + k;
        if (sy < 0) sy = 0;
        if ((unsigned int)sy >= height) sy = (int)(height - 1);
        unsigned int p = buf[(unsigned int)sy * width + x];
        sum_r += (p >> 16) & 0xFF;
        sum_g += (p >> 8) & 0xFF;
        sum_b += p & 0xFF;
        count++;
    }

    if (count > 0) {
        unsigned int or_ = sum_r / count;
        unsigned int og = sum_g / count;
        unsigned int ob = sum_b / count;
        buf[idx] = 0xFF000000u | (or_ << 16) | (og << 8) | ob;
    }
}

/* ---- Bloom: extract bright pixels into separate buffer ---- */

__attribute__((amdgpu_kernel))
void kernel_bloom_extract(const unsigned int* src, unsigned int* bright,
                          unsigned int pixel_count, unsigned int threshold) {
    int idx = __builtin_amdgcn_workitem_id_x()
            + __builtin_amdgcn_workgroup_id_x() * __builtin_amdgcn_workgroup_size_x();
    if ((unsigned int)idx >= pixel_count) return;

    unsigned int p = src[idx];
    unsigned int r = (p >> 16) & 0xFF;
    unsigned int g = (p >> 8) & 0xFF;
    unsigned int b = p & 0xFF;
    /* max channel brightness test */
    unsigned int mx = r;
    if (g > mx) mx = g;
    if (b > mx) mx = b;

    if (mx > threshold) {
        bright[idx] = p;
    } else {
        bright[idx] = 0xFF000000u; /* black */
    }
}

/* ---- GPU-accelerated particle position update ---- */

__attribute__((amdgpu_kernel))
void kernel_particles_tick(int* px, int* py, int* vx, int* vy,
                           unsigned short* lifetime, unsigned char* active,
                           unsigned int count, unsigned int gravity) {
    int idx = __builtin_amdgcn_workitem_id_x()
            + __builtin_amdgcn_workgroup_id_x() * __builtin_amdgcn_workgroup_size_x();
    if ((unsigned int)idx >= count) return;
    if (!active[idx]) return;

    /* integrate velocity */
    px[idx] += vx[idx];
    py[idx] += vy[idx];

    /* apply gravity */
    vy[idx] += (int)gravity;

    /* decrement lifetime */
    if (lifetime[idx] > 0) {
        lifetime[idx]--;
    }
    if (lifetime[idx] == 0) {
        active[idx] = 0;
    }
}

/* ---- GPU aurora borealis rendering ---- */

__attribute__((amdgpu_kernel))
void kernel_aurora_render(unsigned int* framebuffer, unsigned int width,
                          unsigned int height, unsigned int frame,
                          const short* sine_table, unsigned int sine_sz) {
    int idx = __builtin_amdgcn_workitem_id_x()
            + __builtin_amdgcn_workgroup_id_x() * __builtin_amdgcn_workgroup_size_x();
    unsigned int total = width * height;
    if ((unsigned int)idx >= total) return;

    unsigned int x = (unsigned int)idx % width;
    unsigned int y = (unsigned int)idx / width;

    /* dark gradient background */
    int r = 8 - (int)(y * 6 / height);
    int g = 12 - (int)(y * 8 / height);
    int b = 32 - (int)(y * 16 / height);
    if (r < 0) r = 0;
    if (g < 0) g = 0;
    if (b < 0) b = 0;

    /* green/cyan aurora band */
    int band_y = sine_table[(x * 3 + frame * 2) % sine_sz] / 4 + (int)(height / 3);
    int dy = (int)y - band_y;
    if (dy < 0) dy = -dy;
    if (dy < 40) {
        int intensity = (40 - dy) * 255 / 40;
        g += intensity;
        b += intensity / 2;
    }

    /* blue/purple aurora band */
    int band2_y = sine_table[(x * 2 + frame * 3 + 80) % sine_sz] / 3 + (int)(height / 2);
    int dy2 = (int)y - band2_y;
    if (dy2 < 0) dy2 = -dy2;
    if (dy2 < 35) {
        int intensity2 = (35 - dy2) * 255 / 35;
        r += intensity2 / 3;
        b += intensity2;
    }

    /* clamp */
    if (r > 255) r = 255;
    if (g > 255) g = 255;
    if (b > 255) b = 255;

    framebuffer[idx] = 0xFF000000u | ((unsigned int)r << 16)
                     | ((unsigned int)g << 8) | (unsigned int)b;
}

/* ---- Multi-layer compositing blend (GPU-accelerated) ---- */

__attribute__((amdgpu_kernel))
void kernel_composite_blend(const unsigned int* layer_a, const unsigned int* layer_b,
                            unsigned int* output, unsigned int pixel_count,
                            unsigned int alpha_a, unsigned int alpha_b) {
    int idx = __builtin_amdgcn_workitem_id_x()
            + __builtin_amdgcn_workgroup_id_x() * __builtin_amdgcn_workgroup_size_x();
    if ((unsigned int)idx >= pixel_count) return;

    unsigned int a = layer_a[idx];
    unsigned int b = layer_b[idx];

    /* blend layer_a at alpha_a, then layer_b at alpha_b, onto black */
    unsigned int ar = ((a >> 16) & 0xFF) * alpha_a / 255u;
    unsigned int ag = ((a >> 8) & 0xFF) * alpha_a / 255u;
    unsigned int ab = (a & 0xFF) * alpha_a / 255u;

    unsigned int br = ((b >> 16) & 0xFF) * alpha_b / 255u;
    unsigned int bg = ((b >> 8) & 0xFF) * alpha_b / 255u;
    unsigned int bb = (b & 0xFF) * alpha_b / 255u;

    unsigned int or_ = ar + br;
    unsigned int og = ag + bg;
    unsigned int ob = ab + bb;
    if (or_ > 255u) or_ = 255u;
    if (og > 255u) og = 255u;
    if (ob > 255u) ob = 255u;

    output[idx] = 0xFF000000u | (or_ << 16) | (og << 8) | ob;
}

/* ==================================================================
 * GPU Crypto Kernels — Quantum Hardening
 * ================================================================== */

/* Keccak-f[1600] round constants (same as CPU keccak.c) */
__attribute__((address_space(4)))
static const unsigned long long KECCAK_RC_GPU[24] = {
    0x0000000000000001ULL, 0x0000000000008082ULL,
    0x800000000000808AULL, 0x8000000080008000ULL,
    0x000000000000808BULL, 0x0000000080000001ULL,
    0x8000000080008081ULL, 0x8000000000008009ULL,
    0x000000000000008AULL, 0x0000000000000088ULL,
    0x0000000080008009ULL, 0x000000008000000AULL,
    0x000000008000808BULL, 0x800000000000008BULL,
    0x8000000000008089ULL, 0x8000000000008003ULL,
    0x8000000000008002ULL, 0x8000000000000080ULL,
    0x000000000000800AULL, 0x800000008000000AULL,
    0x8000000080008081ULL, 0x8000000000008080ULL,
    0x0000000080000001ULL, 0x8000000080008008ULL
};

/* Keccak-f[1600] permutation — one state per work-item */
__attribute__((amdgpu_kernel))
void kernel_keccak_permute(unsigned long long* states, unsigned int count) {
    int idx = __builtin_amdgcn_workitem_id_x()
            + __builtin_amdgcn_workgroup_id_x() * __builtin_amdgcn_workgroup_size_x();
    if ((unsigned int)idx >= count) return;

    unsigned long long* st = &states[idx * 25];
    unsigned long long C[5], D[5], B[25];

    for (int round = 0; round < 24; round++) {
        /* Theta */
        C[0] = st[0] ^ st[5] ^ st[10] ^ st[15] ^ st[20];
        C[1] = st[1] ^ st[6] ^ st[11] ^ st[16] ^ st[21];
        C[2] = st[2] ^ st[7] ^ st[12] ^ st[17] ^ st[22];
        C[3] = st[3] ^ st[8] ^ st[13] ^ st[18] ^ st[23];
        C[4] = st[4] ^ st[9] ^ st[14] ^ st[19] ^ st[24];

        D[0] = C[4] ^ ((C[1] << 1) | (C[1] >> 63));
        D[1] = C[0] ^ ((C[2] << 1) | (C[2] >> 63));
        D[2] = C[1] ^ ((C[3] << 1) | (C[3] >> 63));
        D[3] = C[2] ^ ((C[4] << 1) | (C[4] >> 63));
        D[4] = C[3] ^ ((C[0] << 1) | (C[0] >> 63));

        for (int i = 0; i < 25; i++) st[i] ^= D[i % 5];

        /* Rho + Pi (hardcoded rotation offsets) */
        B[0]  = st[0];
        B[10] = (st[1]  << 1)  | (st[1]  >> 63);
        B[20] = (st[2]  << 62) | (st[2]  >> 2);
        B[5]  = (st[3]  << 28) | (st[3]  >> 36);
        B[15] = (st[4]  << 27) | (st[4]  >> 37);
        B[16] = (st[5]  << 36) | (st[5]  >> 28);
        B[1]  = (st[6]  << 44) | (st[6]  >> 20);
        B[11] = (st[7]  << 6)  | (st[7]  >> 58);
        B[21] = (st[8]  << 55) | (st[8]  >> 9);
        B[6]  = (st[9]  << 20) | (st[9]  >> 44);
        B[7]  = (st[10] << 3)  | (st[10] >> 61);
        B[17] = (st[11] << 10) | (st[11] >> 54);
        B[2]  = (st[12] << 43) | (st[12] >> 21);
        B[12] = (st[13] << 25) | (st[13] >> 39);
        B[22] = (st[14] << 39) | (st[14] >> 25);
        B[23] = (st[15] << 41) | (st[15] >> 23);
        B[8]  = (st[16] << 45) | (st[16] >> 19);
        B[18] = (st[17] << 15) | (st[17] >> 49);
        B[3]  = (st[18] << 21) | (st[18] >> 43);
        B[13] = (st[19] << 8)  | (st[19] >> 56);
        B[14] = (st[20] << 18) | (st[20] >> 46);
        B[24] = (st[21] << 2)  | (st[21] >> 62);
        B[9]  = (st[22] << 61) | (st[22] >> 3);
        B[19] = (st[23] << 56) | (st[23] >> 8);
        B[4]  = (st[24] << 14) | (st[24] >> 50);

        /* Chi */
        for (int i = 0; i < 25; i += 5) {
            st[i+0] = B[i+0] ^ (~B[i+1] & B[i+2]);
            st[i+1] = B[i+1] ^ (~B[i+2] & B[i+3]);
            st[i+2] = B[i+2] ^ (~B[i+3] & B[i+4]);
            st[i+3] = B[i+3] ^ (~B[i+4] & B[i+0]);
            st[i+4] = B[i+4] ^ (~B[i+0] & B[i+1]);
        }

        /* Iota */
        st[0] ^= KECCAK_RC_GPU[round];
    }
}

/* Reffelt SPN round — T-table + shadow XOR on 256-byte blocks (GPU parallel) */
__attribute__((amdgpu_kernel))
void kernel_reffelt_round(unsigned char* blocks, const unsigned char* shadows,
                          const unsigned char* sbox_table,
                          unsigned int block_count, unsigned int round_idx) {
    int idx = __builtin_amdgcn_workitem_id_x()
            + __builtin_amdgcn_workgroup_id_x() * __builtin_amdgcn_workgroup_size_x();
    if ((unsigned int)idx >= block_count) return;

    unsigned char* blk = &blocks[idx * 256];
    const unsigned char* shd = &shadows[idx * 256];

    /* S-box substitution for each byte */
    for (int i = 0; i < 256; i++)
        blk[i] = sbox_table[blk[i]];

    /* Shadow XOR */
    for (int i = 0; i < 256; i++)
        blk[i] ^= shd[i];

    /* Row shift (8x8 grid of 4-byte tuples, shift left) */
    unsigned char tmp[32];
    for (int y = 0; y < 8; y++) {
        int s_amt = (y * ((int)round_idx + 1)) % 8;
        if (s_amt == 0) continue;
        unsigned char* row = &blk[y * 32];
        for (int x = 0; x < 8; x++) {
            int src = (x + s_amt) % 8;
            for (int c = 0; c < 4; c++)
                tmp[x * 4 + c] = row[src * 4 + c];
        }
        for (int i = 0; i < 32; i++) row[i] = tmp[i];
    }
}
