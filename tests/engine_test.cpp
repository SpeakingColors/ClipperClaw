// Everything the manual promises about the sound, measured on the real engine.
#include "ClipEngine.h"
#include <cstdio>
#include <functional>
#include <random>
using namespace cc;
static int fails = 0;
#define CHECK(c, ...) do { const bool ok_ = (c); if (! ok_) ++fails; std::printf("%s ", ok_ ? "ok:  " : "FAIL:"); std::printf(__VA_ARGS__); std::printf("\n"); } while (0)
using Sig = std::vector<float>;
static Sig make(int n, std::function<double(int)> f) { Sig s((size_t) n); for (int i = 0; i < n; ++i) s[(size_t) i] = (float) f(i); return s; }
static Sig run(Engine& e, Sig x, int block = 128, std::function<void(int)> at = {})
{
    Sig r = x; for (size_t i = 0; i < x.size(); i += (size_t) block) { if (at) at((int) i); const int n = (int) std::min((size_t) block, x.size() - i); e.process(&x[i], &r[i], n); } return x;
}
static std::unique_ptr<Engine> eng(const Params& p, double sr = 48000) { auto e = std::make_unique<Engine>(); e->setParams(p); e->prepare(sr); return e; }
static double peak(const Sig& s, size_t from = 0) { double m = 0; for (size_t i = from; i < s.size(); ++i) m = std::max(m, (double) std::abs(s[i])); return m; }

/** Energy that is not a harmonic of f (below Nyquist), against the fundamental, dB. f sits on a bin. */
static double alias(const Sig& s, int bin, int N)
{
    double tot = 0, harm = 0, fund = 0; const size_t o = s.size() - (size_t) N; for (int i = 0; i < N; ++i) tot += (double) s[o + (size_t) i] * s[o + (size_t) i]; tot /= N;
    for (int h = 0; h * bin < N / 2; ++h)
    {
        double c = 0, q = 0; for (int i = 0; i < N; ++i) { const double p = 2 * kPi * (double) ((int64_t) h * bin * i % N) / N; c += s[o + (size_t) i] * std::cos(p); q += s[o + (size_t) i] * std::sin(p); }
        const double e = h == 0 ? c * c / N / N : 2 * (c * c + q * q) / N / N; harm += e; if (h == 1) fund = e;
    }
    return 10 * std::log10(std::max(1e-20, tot - harm) / fund);
}

int main()
{
    std::mt19937 rng(7); std::uniform_real_distribution<double> U(-1, 1);
    const int lat = Engine::kLatency; Params p; p.inDb = 0; p.ceilDb = -1; p.knee = 0;
    const auto quiet = make(20000, [&](int) { return .5 * U(rng); });
    for (int os = 0; os < 4; ++os) for (int sh = 0; sh < 2; ++sh)
    {
        p.os = os; p.shape = sh; auto y = run(*eng(p), quiet); int bad = 0; for (size_t i = (size_t) lat; i < y.size(); ++i) bad += y[i] != quiet[i - (size_t) lat];
        CHECK(bad == 0, "under the ceiling nothing changes, bit for bit (oversampling %d, shape %d)", os, sh);
    }
    p.ceilDb = -3; p.inDb = 12; p.bypass = true; { auto y = run(*eng(p), quiet); int bad = 0; for (size_t i = (size_t) lat; i < y.size(); ++i) bad += y[i] != quiet[i - (size_t) lat]; CHECK(bad == 0, "Bypass is the untouched input, only delayed"); } p.bypass = false;

    // latency is the same for all settings, and clipped audio lines up with the clean signal
    for (int os = 0; os < 4; ++os)
    {
        p = {}; p.os = os; p.inDb = 6; p.ceilDb = -3; p.shape = Hard; auto x = make(9600, [](int i) { return .9 * std::sin(2 * kPi * 100 * i / 48000.); }); auto y = run(*eng(p), x);
        double worst = 0; const float c = dbToLin(-3); for (size_t i = 2000; i < y.size(); ++i) worst = std::max(worst, (double) std::abs(y[i] - std::clamp(x[i - (size_t) lat] * dbToLin(6), -c, c)));
        CHECK(worst < .04, "os %d: 100 Hz follows the flat cut in time (largest difference %.4f)", os, worst);
    }
    // ceiling holds, every shape, on hot material and noise
    for (int os = 0; os < 4; ++os) for (int sh = 0; sh < 3; ++sh)
    {
        p = {}; p.os = os; p.shape = sh; p.inDb = 18; p.ceilDb = -2; p.knee = 30; auto x = make(48000, [&](int i) { return i % 9600 < 4800 ? U(rng) : std::sin(2 * kPi * 9000 * i / 48000.) * .9; });
        const double m = linToDb((float) peak(run(*eng(p), x))); CHECK(m <= -2 + .001, "os %d shape %d: peak %.3f dB, ceiling -2", os, sh, m);
    }
    // aliasing
    const int N = 8192; double worst4[2] = { -200, -200 };
    for (double f : { 1000., 3000., 9000., 12000. }) for (int sh = 0; sh < 2; ++sh)
    {
        const int bin = (int) std::lround(f * N / 48000) | 1; std::printf("      %5.0f Hz, +12 dB, shape %d:", f, sh); double r[4];
        for (int os = 0; os < 4; ++os) { p = {}; p.os = os; p.shape = sh; p.knee = 30; p.inDb = 12; p.ceilDb = 0; r[os] = alias(run(*eng(p), make(3 * N, [&](int i) { return .5 * std::sin(2 * kPi * bin * (double) i / N); })), bin, N); std::printf("  %s %.0f dB", os == 0 ? "off" : os == 1 ? "2x" : os == 2 ? "4x" : "8x", r[os]); }
        std::printf("\n"); if (f < 10000) worst4[sh] = std::max(worst4[sh], r[2]); else CHECK(r[2] < -45, "12 kHz at 4x: %.0f dB", r[2]); CHECK(r[1] < r[0] - 10 && r[2] < r[1] + 2 && r[3] < r[2] + 2, "more oversampling is never worse at %.0f Hz", f);
    }
    CHECK(worst4[1] < -72, "4x Smooth, up to 9 kHz: worst alias %.0f dB", worst4[1]);
    // changes do not click: a sine with a change every 100 ms must not jump more than the sine itself does
    {
        auto jump = [&](std::function<void(Engine&, int)> f, Params q) { auto e = eng(q); auto x = make(48000, [](int i) { return .7 * std::sin(2 * kPi * 220 * i / 48000.); }); auto y = run(*e, x, 64, [&](int i) { if (i % 4800 == 0) f(*e, i / 4800); });
            double m = 0; for (size_t i = 3000; i < y.size(); ++i) m = std::max(m, (double) std::abs(y[i] - 2 * y[i - 1] + y[i - 2])); return m; };      // second difference: clicks stand out
        Params q; q.inDb = 6; q.ceilDb = -2; q.knee = 40; double base = 0; for (int sh = 0; sh < 3; ++sh) for (float g : { 0.f, 6.f, 12.f }) for (float c : { 0.f, -2.f, -6.f }) { Params k = q; k.shape = sh; k.inDb = g; k.ceilDb = c; base = std::max(base, jump([](Engine&, int) {}, k)); }
        const double sh = jump([q](Engine& e, int k) mutable { q.shape = k % 3; e.setParams(q); }, q), os = jump([q](Engine& e, int k) mutable { q.os = k % 4; e.setParams(q); }, q), by = jump([q](Engine& e, int k) mutable { q.bypass = k & 1; e.setParams(q); }, q),
                     ma = jump([q](Engine& e, int k) mutable { q.bypass = true; q.match = k & 1; e.setParams(q); }, q), kn = jump([q](Engine& e, int k) mutable { q.inDb = k % 2 ? 12.f : 0.f; q.ceilDb = k % 3 ? -6.f : 0.f; e.setParams(q); }, q);
        CHECK(sh < base + .006 && os < base + .006 && by < base + .006 && ma < base + .006 && kn < base + .006, "no clicks: still %.4f, shape %.4f, oversampling %.4f, bypass %.4f, match %.4f, knobs %.4f", base, sh, os, by, ma, kn);
    }
    // Auto and Match on four kinds of sound
    const char* nm[4] = { "bass", "drums", "lead", "mix" };
    for (int k = 0; k < 4; ++k)
    {
        auto x = make(48000 * 4, [&](int i) { const double t = i / 48000., b = std::fmod(t, .4); const double bass = .8 * std::sin(2 * kPi * 50 * t), dr = std::sin(2 * kPi * 60 * b + 8 * (1 - std::exp(-30 * b))) * std::exp(-9 * b) + .3 * U(rng) * std::exp(-60 * b), ld = .5 * (2 * std::fmod(t * 440, 1) - 1) * std::exp(-3 * b);
            return .8 * (k == 0 ? bass : k == 1 ? dr : k == 2 ? ld : .4 * bass + .6 * dr + .3 * ld); });
        p = {}; p.ceilDb = -1; auto e = eng(p); run(*e, x); float drive = 0; const bool ok = findDrive(e->scope, p, 3, 48000, drive); p.inDb = drive; auto e2 = eng(p); run(*e2, x);
        const float got = e2->scope.rmsOut - e2->scope.rmsIn; CHECK(ok && std::abs(got - 3) < .35f, "Auto Medium on %s: In %.1f dB gives %+.2f dB RMS", nm[k], drive, got);
        p.bypass = p.match = true; auto e3 = eng(p); auto y = run(*e3, x); double o = 0, c = 0; auto wet = [&] { Params q = p; q.bypass = false; return run(*eng(q), x); }(); for (size_t i = 96000; i < y.size(); ++i) { o += y[i] * (double) y[i]; c += wet[i] * (double) wet[i]; }
        CHECK(std::abs(10 * std::log10(o / c)) < .4, "Match on %s: %.2f dB from the clipped level", nm[k], 10 * std::log10(o / c));
    }
    { auto e = eng({}); run(*e, Sig(48000, 0.f)); float d; CHECK(! findDrive(e->scope, {}, 3, 48000, d), "Auto says so when there is nothing to measure"); }
    // rough treatment
    for (double sr : { 22050., 44100., 96000., 192000. })
    {
        p = {}; auto e = eng(p, sr); auto x = make(60000, [&](int i) { return i < 100 ? 1e6 * U(rng) : 2 * U(rng); }); auto y = run(*e, x, 37, [&](int i) { if (i % 370 == 0) { p.os = rng() % 4; p.shape = rng() % 3; p.knee = (float) (rng() % 101); p.inDb = (float) (rng() % 25); p.ceilDb = -(float) (rng() % 13); p.dry = (float) (rng() % 101); p.bypass = rng() % 5 == 0; e->setParams(p); } });
        bool fin = true; for (float v : y) fin = fin && std::isfinite(v); auto z = run(*e, Sig(20000, 0.f)); CHECK(fin && peak(z, 2000) < 1e-9, "random settings at %.0f Hz: finite, and silence stays silence", sr);
    }
    // stereo: channels do not leak
    { p = {}; p.inDb = 12; p.ceilDb = -3; auto e = eng(p); auto l = make(9600, [](int i) { return std::sin(i * .05); }); Sig r(l.size(), 0.f); e->process(l.data(), r.data(), (int) l.size()); CHECK(peak(r) == 0, "left does not leak into right"); }
    std::printf(fails ? "%d FAILED\n" : "all passed\n", fails); return fails != 0;
}
