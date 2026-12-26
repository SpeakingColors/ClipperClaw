// Clipper Claw engine. No JUCE in here, so the tests run without a host.
//
// The clean signal is only delayed. What the clipper takes away (the residual) is worked out at the high rate, filtered
// back down and subtracted. A signal that stays under the knee therefore passes bit for bit, at every oversampling setting.
//   residual of every shape:  r(x) = u - w tanh(u / w),  u = |x| - T     (T = knee start, w = knee width, ceiling = T + w)
//   Hard: T = c, w = 0.   Smooth: T = c (1 - knee), w = c knee.   Warm: T = 0, w = c.
// Shapes are two numbers, so changing the shape glides like a knob. Residual uses first order antiderivative anti-aliasing.
#pragma once
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <memory>
#include <vector>

namespace cc
{
constexpr double kPi = 3.14159265358979323846;
inline float dbToLin(float d) { return std::pow(10.f, d * .05f); }
inline float linToDb(float x) { return 20.f * std::log10(std::max(std::abs(x), 1e-9f)); }

enum Shape { Hard = 0, Smooth = 1, Warm = 2 };
struct Params
{
    float inDb = 0, outDb = 0, ceilDb = 0, knee = 15, dry = 0, wet = 100;     // knee, dry, wet in percent
    int shape = Smooth, os = 2;                                              // os: 0 Off, 1 2x, 2 4x, 3 8x
    bool bypass = false, match = false;
};
struct Derived { float g, T, w, dry, wet, trim; float ceiling() const { return T + w; } };
inline Derived derive(const Params& p)
{
    const float c = dbToLin(p.ceilDb), k = p.knee * .01f;
    const float w = p.shape == Hard ? 0.f : p.shape == Warm ? c : c * k;
    return { dbToLin(p.inDb), c - w, w, p.dry * .01f, p.wet * .01f, dbToLin(p.outDb) };
}

inline double residual(double x, double T, double w)
{
    const double a = std::abs(x), u = a - T; if (u <= 0) return 0;
    const double r = w > 1e-7 ? u - w * std::tanh(u / w) : u; return x < 0 ? -r : r;
}
inline double lncosh(double z) { z = std::abs(z); return z < 1e-3 ? z * z * .5 : z + std::log1p(std::exp(-2 * z)) - 0.69314718055994530942; }
inline double residualInt(double x, double T, double w)      // antiderivative of residual(), even
{
    const double u = std::abs(x) - T; if (u <= 0) return 0;
    return w > 1e-7 ? u * u * .5 - w * w * lncosh(u / w) : u * u * .5;
}
/** Static clip curve, used by the displays, Auto and the ceiling. */
inline float clipStatic(float x, float T, float w) { return (float) (x - residual(x, T, w)); }

inline double bessel0(double x) { double s = 1, t = 1; for (int k = 1; k < 40; ++k) { t *= (x / (2 * k)) * (x / (2 * k)); s += t; } return s; }

/** Filters of one oversampling factor. Shared by every instance, built before audio starts. */
struct Kernels
{
    static constexpr int kUp = 32, kDown = 32;                   // half lengths in base samples
    int os; std::vector<float> up, down; int downLen;            // up: os rows of 2 kUp taps (time reversed); down: odd length
    explicit Kernels(int o) : os(o), up((size_t) o * 2 * kUp), downLen(2 * kDown * o + 1)
    {
        const double bu = 8.5, b0 = bessel0(bu);
        for (int j = 0; j < os; ++j)                             // points half a fast sample before k / os: the ends of each ADAA step
        {
            const double fr = (j + .5) / os; double sum = 0; float* h = &up[(size_t) j * 2 * kUp];
            std::array<double, 2 * kUp> v {};
            for (int m = 0; m < 2 * kUp; ++m)
            {
                const double d = fr - (m - (kUp - 1)), s = std::abs(d) < 1e-12 ? 1 : std::sin(kPi * d) / (kPi * d), r = d / kUp;
                v[(size_t) m] = std::abs(r) < 1 ? s * bessel0(bu * std::sqrt(1 - r * r)) / b0 : 0; sum += v[(size_t) m];
            }
            for (int m = 0; m < 2 * kUp; ++m) h[m] = (float) (v[(size_t) m] / sum);
        }
        down.resize((size_t) downLen); const int c = kDown * os; double sum = 0; std::vector<double> v((size_t) downLen);
        for (int m = 0; m < downLen; ++m)
        {
            const double d = m - c, f = .5 / os, s = d == 0 ? 2 * f : std::sin(2 * kPi * f * d) / (kPi * d), r = d / (c + 1);
            v[(size_t) m] = s * bessel0(bu * std::sqrt(std::max(0., 1 - r * r))) / b0; sum += v[(size_t) m];
        }
        for (int m = 0; m < downLen; ++m) down[(size_t) m] = (float) (v[(size_t) m] / sum);
    }
    static const Kernels& get(int osIndex) { static const Kernels k2(2), k4(4), k8(8); return osIndex <= 1 ? k2 : osIndex == 2 ? k4 : k8; }
};
inline float dot(const float* a, const float* b, int n)
{
    float s[8] = {}; int i = 0;
    for (; i + 8 <= n; i += 8) for (int k = 0; k < 8; ++k) s[k] += a[i + k] * b[i + k];
    float t = 0; for (float v : s) t += v; for (; i < n; ++i) t += a[i] * b[i]; return t;
}

/** What the clipper takes away from one channel, delayed by kUp + kDown samples. */
class ResidualPath
{
public:
    void prepare(int osIndex)
    {
        idx = osIndex; if (idx == 0) { k = nullptr; } else { k = &Kernels::get(idx); }
        xh.fill(0); xi = 0; hist.fill(0); hi = 0; prev = 0; prevF = 0; active = 0; std::fill(offDelay.begin(), offDelay.end(), 0.f); oi = 0;
    }
    float step(float x, float T, float w, bool moving)
    {
        constexpr int U = 2 * Kernels::kUp;
        if (idx == 0)                                              // Off: the plain curve, sample exact, no filters
        {
            const float o = offDelay[(size_t) oi]; offDelay[(size_t) oi] = (float) residual(x, T, w); oi = (oi + 1) % kLat; return o;
        }
        xh[(size_t) xi] = xh[(size_t) (xi + U)] = x; xi = (xi + 1) % U; const float* xw = &xh[(size_t) xi];
        const int os = k->os, H = k->downLen;
        if (moving) prevF = residualInt(prev, T, w);
        for (int j = 0; j < os; ++j)
        {
            const double v = dot(&k->up[(size_t) (j * U)], xw, U), F = residualInt(v, T, w), d = v - prev;
            const double r = (F == 0 && prevF == 0) ? 0 : std::abs(d) > 1e-5 ? (F - prevF) / d : residual((v + prev) * .5, T, w);
            prev = v; prevF = F; push((float) r); if (r != 0) active = H + os;
        }
        if (active <= 0) return 0.f;                               // nothing was cut lately: exactly nothing to take away
        active -= os;
        // newest fast sample belongs to (base + (os-1)/os + 0): offset so every factor has the same whole latency
        const int start = (hi - H - (os - 1) + kHist) % kHist;
        return dot(k->down.data(), &hist[(size_t) start], H);
    }
    static constexpr int kLat = Kernels::kUp + Kernels::kDown;
private:
    static constexpr int kHist = 1024;
    void push(float r) { hist[(size_t) hi] = r; hist[(size_t) (hi + kHist)] = r; hi = (hi + 1) % kHist; }
    int idx = 0; const Kernels* k = nullptr; int xi = 0, hi = 0, active = 0, oi = 0; double prev = 0, prevF = 0;
    std::array<float, 4 * Kernels::kUp> xh {}; std::array<float, 2 * kHist> hist {}; std::array<float, (size_t) kLat> offDelay {};
};

/** Filtering back down lifts the flat tops a little over the ceiling, also between the samples. A short look-ahead gain,
    the same for both channels and driven by the true peak (4x), brings those back: nothing in the wet signal goes above it. */
class CeilingGuard
{
public:
    static constexpr int L = 65, kTaps = 24, kLat = L - 1 + kTaps / 2;
    CeilingGuard()
    {
        double s = 0; for (int i = 0; i < L; ++i) { win[(size_t) i] = (float) (.5 - .5 * std::cos(2 * kPi * (i + 1) / (L + 1))); s += win[(size_t) i]; } for (auto& v : win) v = (float) (v / s);
        for (int j = 0; j < 3; ++j)
        {
            const double fr = (j + 1) * .25; double sum = 0; std::array<double, kTaps> v {};
            for (int m = 0; m < kTaps; ++m) { const double d = fr - (m - (kTaps / 2 - 1)), r = d / (kTaps / 2); v[(size_t) m] = std::sin(kPi * d) / (kPi * d) * bessel0(6 * std::sqrt(std::max(0., 1 - r * r))) / bessel0(6); sum += v[(size_t) m]; }
            for (int m = 0; m < kTaps; ++m) tp[(size_t) j][(size_t) m] = (float) (v[(size_t) m] / sum);
        }
        reset();
    }
    void reset() { need.fill(1); low.fill(1); l.fill(0); r.fill(0); p = q = 0; quiet = 2 * L; hot = 0; }
    void step(float& a, float& b, float c, bool on = true)
    {
        l[(size_t) q] = l[(size_t) (q + N)] = a; r[(size_t) q] = r[(size_t) (q + N)] = b; q = (q + 1) % N;
        const float* lw = &l[(size_t) (q + N - kTaps)]; const float* rw = &r[(size_t) (q + N - kTaps)];      // last kTaps samples, oldest first
        const float s = std::max(std::abs(a), std::abs(b)); if (on && s > c * .5f) hot = kTaps + 1;            // only look closer when it is loud
        float m = std::max(std::abs(lw[kTaps / 2 - 1]), std::abs(rw[kTaps / 2 - 1]));
        if (hot > 0) { --hot; for (auto& h : tp) m = std::max({ m, std::abs(dot(h.data(), lw, kTaps)), std::abs(dot(h.data(), rw, kTaps)) }); }
        const float n = on && m > c && c > 0 ? c / m : 1.f; quiet = n < 1.f ? 0 : std::min(quiet + 1, 2 * L);
        need[(size_t) p] = n; float g = 1;
        if (quiet < 2 * L) { float mn = 1; for (float v : need) mn = std::min(mn, v); low[(size_t) p] = mn; g = 0; for (int i = 0; i < L; ++i) g += win[(size_t) i] * low[(size_t) (p >= i ? p - i : p - i + L)]; }
        else low[(size_t) p] = 1;
        p = (p + 1) % L; a = l[(size_t) (q + N - 1 - kLat)] * g; b = r[(size_t) (q + N - 1 - kLat)] * g;
        if (g < 1.f) { a = std::clamp(a, -c, c); b = std::clamp(b, -c, c); }
    }
private:
    static constexpr int N = 128; std::array<std::array<float, kTaps>, 3> tp {};
    std::array<float, L> win {}, need {}, low {}; std::array<float, 2 * N> l {}, r {}; int p = 0, q = 0, quiet = 0, hot = 0;
};

/** Everything the window draws, written by the audio thread, read by the window. Each number is its own relaxed atomic. */
struct Scope
{
    struct Bucket { std::atomic<float> preMax { 0 }, preMin { 0 }, wetMax { 0 }, wetMin { 0 }; };
    static constexpr int kFine = 1 << 18, kMip = 16, kCoarse = kFine / kMip, kRaw = 1 << 18, kFft = 8192;
    std::vector<Bucket> fine = std::vector<Bucket>(kFine), coarse = std::vector<Bucket>(kCoarse); std::atomic<int64_t> written { 0 };      // finished fine buckets
    using Ring = std::vector<std::atomic<float>>; Ring rawL = Ring(kRaw), rawR = Ring(kRaw), outMono = Ring(kFft), cutMono = Ring(kFft);
    std::atomic<int64_t> rawPos { 0 };
    std::atomic<int> bucketSize { 8 };
    std::atomic<float> inPk { 0 }, outPk { 0 }, gr { 1 }, livePk { 0 };
    std::atomic<float> clipPct { 0 }, cutDb { 0 }, rmsIn { -120 }, rmsOut { -120 }, pkIn { -120 }, pkOut { -120 };
    std::atomic<double> bpm { 120 }, ppq { 0 }; std::atomic<int64_t> ppqAt { 0 }; std::atomic<bool> playing { false };
    static void rise(std::atomic<float>& a, float v) { if (v > a.load(std::memory_order_relaxed)) a.store(v, std::memory_order_relaxed); }
};

class Engine
{
public:
    static constexpr int kLatency = ResidualPath::kLat + CeilingGuard::kLat;
    Scope scope;

    void prepare(double sampleRate)
    {
        sr = sampleRate; a = (float) (1 - std::exp(-1 / (.010 * sr))); fadeStep = (float) (1 / (.012 * sr));
        Kernels::get(1); osNow = target.os; for (int s = 0; s < 2; ++s) for (auto& p : path[s]) p.prepare(osNow);
        guard.reset(); guardOld.reset(); cur = 0; fade = 1; dl.fill({}); dg.fill({}); dp = 0; hist.fill({}); hp = 0; d = goal; byp = target.bypass ? 1.f : 0.f; mg = 1;
        const int bs = std::max(1, (int) std::lround(8 * sr / 48000)); scope.bucketSize = bs; bN = 0; clearBucket(); clearBucketC(); cN = 0;
        blockLen = std::max(1, (int) (sr * .01)); st = {}; blocks.fill({}); bi = 0; sum = {};
    }
    void setParams(const Params& p) { target = p; goal = derive(p); }

    void process(float* L, float* R, int n)                        // R may be the same pointer as L (mono)
    {
        const float bt = target.bypass ? 1.f : 0.f, mt = target.match ? matchGain() : 1.f;
        for (int i = 0; i < n; ++i)
        {
            const bool moving = glide(d.T, goal.T) | glide(d.w, goal.w); glide(d.g, goal.g); glide(d.dry, goal.dry); glide(d.wet, goal.wet); glide(d.trim, goal.trim); glide(byp, bt); mg += (mt - mg) * a * .2f;
            const float c = d.T + d.w; const std::array<float, 2> in { L[i], R[i] }, x { in[0] * d.g, in[1] * d.g };
            if (fade >= 1 && target.os != osNow) startSwitch();
            // clean signal, delayed to meet the residual
            const auto old = dl[(size_t) dp]; dl[(size_t) dp] = { in[0], in[1], x[0], x[1] }; dp = (dp + 1) % ResidualPath::kLat;
            hist[(size_t) hp] = x; hp = (hp + 1) % kPrime;
            float w0 = old[2] - path[cur][0].step(x[0], d.T, d.w, moving), w1 = old[3] - path[cur][1].step(x[1], d.T, d.w, moving);
            guard.step(w0, w1, c, osNow != 0);
            if (fade < 1)
            {
                float o0 = old[2] - path[1 - cur][0].step(x[0], d.T, d.w, moving), o1 = old[3] - path[1 - cur][1].step(x[1], d.T, d.w, moving);
                guardOld.step(o0, o1, c, osOld != 0); fade = std::min(1.f, fade + fadeStep); const float q = fade * fade * (3 - 2 * fade);
                w0 = o0 + (w0 - o0) * q; w1 = o1 + (w1 - o1) * q;
            }
            const auto dry = dg[(size_t) gp]; dg[(size_t) gp] = old; gp = (gp + 1) % CeilingGuard::kLat;
            const float y0 = (dry[0] * d.dry + w0 * d.wet) * d.trim, y1 = (dry[1] * d.dry + w1 * d.wet) * d.trim;
            const float b = mg * byp, k = 1 - byp; L[i] = y0 * k + dry[0] * b; R[i] = y1 * k + dry[1] * b;
            measure(dry, w0, w1, y0, y1, L[i], R[i], c);
        }
    }
    /** Loudness change of the clipper over the last seconds, as a gain for the bypassed sound. */
    float matchGain() const { return sum.in > 1e-9 && sum.out > 1e-12 ? (float) std::clamp(std::sqrt(sum.out / sum.in), .06, 16.) : 1.f; }
    void setTransport(double bpmNow, double ppqNow, bool playing)
    {
        scope.bpm = bpmNow; scope.playing = playing; scope.ppq = ppqNow; scope.ppqAt = scope.written.load(std::memory_order_relaxed);
    }

private:
    static constexpr int kPrime = 3 * ResidualPath::kLat + 40;
    using Quad = std::array<float, 4>;
    bool glide(float& v, float t) const { if (v == t) return false; const float s = (t - v) * a; v = std::abs(t - v) < 1e-6f || v + s == v ? t : v + s; return true; }
    void startSwitch()
    {
        osOld = osNow; osNow = target.os; cur = 1 - cur; guardOld = guard; guard.reset();
        for (int ch = 0; ch < 2; ++ch) path[cur][(size_t) ch].prepare(osNow);
        // warm the new path (and its guard) with the last samples, so the crossfade starts from a settled filter
        for (int i = 0; i < kPrime; ++i)
        {
            const auto& x = hist[(size_t) ((hp + i) % kPrime)]; const auto& cl = i >= ResidualPath::kLat ? hist[(size_t) ((hp + i - ResidualPath::kLat) % kPrime)] : hist[(size_t) hp];
            float g0 = cl[0] - path[cur][0].step(x[0], d.T, d.w, i == 0), g1 = cl[1] - path[cur][1].step(x[1], d.T, d.w, i == 0);
            if (i < ResidualPath::kLat) g0 = g1 = 0;
            guard.step(g0, g1, d.T + d.w, osNow != 0);
        }
        fade = 0;
    }

    struct Block { double in = 0, out = 0; float pre = 0, wet = 0, pin = 0, pout = 0; int clipped = 0; };
    void clearBucket() { b0 = -1e9f; b1 = 1e9f; b2 = -1e9f; b3 = 1e9f; }
    void clearBucketC() { c0 = -1e9f; c1 = 1e9f; c2 = -1e9f; c3 = 1e9f; }
    static void put(Scope::Bucket& b, float p, float q, float r, float s) { b.preMax.store(p, std::memory_order_relaxed); b.preMin.store(q, std::memory_order_relaxed); b.wetMax.store(r, std::memory_order_relaxed); b.wetMin.store(s, std::memory_order_relaxed); }
    void measure(const Quad& dry, float w0, float w1, float y0, float y1, float o0, float o1, float c)
    {
        // the louder channel is drawn
        const bool r = std::abs(dry[3]) > std::abs(dry[2]); const float p = r ? dry[3] : dry[2], w = r ? w1 : w0;
        b0 = std::max(b0, p); b1 = std::min(b1, p); b2 = std::max(b2, w); b3 = std::min(b3, w);
        if (++bN >= scope.bucketSize.load(std::memory_order_relaxed))
        {
            const auto n = scope.written.load(std::memory_order_relaxed); put(scope.fine[(size_t) (n % Scope::kFine)], b0, b1, b2, b3);
            c0 = std::max(c0, b0); c1 = std::min(c1, b1); c2 = std::max(c2, b2); c3 = std::min(c3, b3);
            if ((n + 1) % Scope::kMip == 0) { put(scope.coarse[(size_t) ((n / Scope::kMip) % Scope::kCoarse)], c0, c1, c2, c3); clearBucketC(); }
            scope.written.store(n + 1, std::memory_order_release); clearBucket(); bN = 0;
        }
        const auto rp = scope.rawPos.load(std::memory_order_relaxed); const auto ri = (size_t) (rp % Scope::kRaw), fi = (size_t) (rp % Scope::kFft);
        scope.rawL[ri].store(dry[0], std::memory_order_relaxed); scope.rawR[ri].store(dry[1], std::memory_order_relaxed);
        scope.outMono[fi].store((o0 + o1) * .5f, std::memory_order_relaxed); scope.cutMono[fi].store((dry[2] - w0 + dry[3] - w1) * .5f, std::memory_order_relaxed);
        scope.rawPos.store(rp + 1, std::memory_order_release);
        const float ai = std::max(std::abs(dry[0]), std::abs(dry[1])), ao = std::max(std::abs(o0), std::abs(o1)), ap = std::abs(p), aw = std::abs(w), ay = std::max(std::abs(y0), std::abs(y1));
        pkI = std::max(pkI, ai); pkO = std::max(pkO, ao); if (ap > c && aw > 1e-5f) grM = std::max(grM, ap / aw);
        st.in += (double) dry[0] * dry[0] + (double) dry[1] * dry[1]; st.out += (double) y0 * y0 + (double) y1 * y1;
        st.pre = std::max(st.pre, ap); st.wet = std::max(st.wet, aw); st.pin = std::max(st.pin, ai); st.pout = std::max(st.pout, ay); if (ap > c * 1.0001f) ++st.clipped;
        if (++sN >= blockLen) endBlock();
    }
    void endBlock()
    {
        sN = 0; Scope::rise(scope.inPk, pkI); Scope::rise(scope.outPk, pkO); Scope::rise(scope.gr, grM); scope.livePk = pkI; pkI = pkO = 0; grM = 1;
        const bool silent = st.in < 1e-9 * blockLen;                // silence does not wash the numbers away
        if (! silent)
        {
            auto& b = blocks[(size_t) bi]; b = st; bi = (bi + 1) % kBlocks; filled = std::min(filled + 1, kBlocks);
            Block t; for (auto& v : blocks) { t.in += v.in; t.out += v.out; t.clipped += v.clipped; t.pre = std::max(t.pre, v.pre); t.wet = std::max(t.wet, v.wet); t.pin = std::max(t.pin, v.pin); t.pout = std::max(t.pout, v.pout); }
            sum = t; const double n = 2. * blockLen * filled;
            scope.rmsIn = (float) (10 * std::log10(t.in / n + 1e-12)); scope.rmsOut = (float) (10 * std::log10(t.out / n + 1e-12));
            scope.pkIn = linToDb(t.pin); scope.pkOut = linToDb(t.pout); scope.clipPct = (float) (100. * t.clipped / ((double) blockLen * filled));
            scope.cutDb = std::max(0.f, linToDb(t.pre) - linToDb(t.wet));
        }
        st = {};
    }

    static constexpr int kBlocks = 320;                             // 3.2 s
    double sr = 48000; float a = .01f, fadeStep = .01f; Params target; Derived goal = derive({}), d = goal;
    ResidualPath path[2][2]; int cur = 0, osNow = 2, osOld = 2; float fade = 1, byp = 0, mg = 1; CeilingGuard guard, guardOld;
    std::array<Quad, (size_t) ResidualPath::kLat> dl {}; std::array<Quad, (size_t) CeilingGuard::kLat> dg {}; int dp = 0, gp = 0;
    std::array<std::array<float, 2>, (size_t) kPrime> hist {}; int hp = 0;
    int bN = 0, cN = 0, sN = 0, blockLen = 480, bi = 0, filled = 0; float b0 = 0, b1 = 0, b2 = 0, b3 = 0, c0 = 0, c1 = 0, c2 = 0, c3 = 0, pkI = 0, pkO = 0, grM = 1;
    Block st, sum; std::array<Block, (size_t) kBlocks> blocks {};
};

/** Auto: the In gain (dB) that makes the recent sound louder by goalDb RMS at these settings. Returns false when it was silent. */
inline bool findDrive(const Scope& s, Params p, float goalDb, double sr, float& result)
{
    const auto end = s.rawPos.load(std::memory_order_acquire); const int n = (int) std::min<int64_t>(end, std::min<int64_t>(Scope::kRaw - 8192, (int64_t) (sr * 4)));
    std::vector<float> x; x.reserve((size_t) n * 2); double in = 0;
    for (auto i = end - n; i < end; ++i) for (auto* c : { &s.rawL, &s.rawR }) { const float v = (*c)[(size_t) (i % Scope::kRaw)].load(std::memory_order_relaxed); x.push_back(v); in += (double) v * v; }
    if (n < (int) (sr * .2) || in / (double) x.size() < 1e-7) return false;
    float lo = 0, hi = 24;
    for (int k = 0; k < 11; ++k)
    {
        p.inDb = (lo + hi) * .5f; const auto d = derive(p); double out = 0;
        for (float v : x) { const float q = v * d.g; const double y = (v * d.dry + clipStatic(q, d.T, d.w) * d.wet) * d.trim; out += y * y; }
        (10 * std::log10(out / in) < goalDb ? lo : hi) = p.inDb;
    }
    result = std::round(hi * 10) / 10; return true;
}
}
