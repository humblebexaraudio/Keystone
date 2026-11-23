// Keystone DSP tests (no JUCE needed).
#include "../Source/KeystoneDSP.h"

#include <cstdio>
#include <functional>
#include <random>
#include <string>

using namespace keystone;

static int failures = 0, checks = 0;
#define CHECK(cond, ...)                                                    \
    do {                                                                    \
        ++checks;                                                           \
        if (! (cond)) { ++failures; std::printf ("  FAIL %s:%d  ", __FILE__, __LINE__); \
                        std::printf (__VA_ARGS__); std::printf ("\n"); }    \
    } while (0)

static Params flatParams()
{
    Params p;
    p.amount = 0.0f;
    p.gainDb = 0.0f;
    p.ceilingDb = 0.0f;
    p.widthPct = 100.0f;
    p.monoBassHz = 0.0f;
    return p;
}

struct Stereo { std::vector<float> l, r; };

static Stereo pinkNoise (double fs, double seconds, double rmsDb, unsigned seed, double corr = 0.8)
{
    std::mt19937 rng (seed);
    std::normal_distribution<double> n (0.0, 1.0);
    const size_t N = (size_t) (fs * seconds);
    Stereo s; s.l.resize (N); s.r.resize (N);
    double b[2][7] {};
    auto pink = [&] (int c, double w) {
        auto& q = b[c];
        q[0] = 0.99886 * q[0] + w * 0.0555179; q[1] = 0.99332 * q[1] + w * 0.0750759;
        q[2] = 0.96900 * q[2] + w * 0.1538520; q[3] = 0.86650 * q[3] + w * 0.3104856;
        q[4] = 0.55000 * q[4] + w * 0.5329522; q[5] = -0.7616 * q[5] - w * 0.0168980;
        const double out = q[0] + q[1] + q[2] + q[3] + q[4] + q[5] + q[6] + w * 0.5362;
        q[6] = w * 0.115926;
        return out * 0.11;
    };
    double acc = 0;
    for (size_t i = 0; i < N; ++i)
    {
        const double c = n (rng), a = n (rng), bb = n (rng);
        const double wl = std::sqrt (corr) * c + std::sqrt (1 - corr) * a;
        const double wr = std::sqrt (corr) * c + std::sqrt (1 - corr) * bb;
        s.l[i] = (float) pink (0, wl); s.r[i] = (float) pink (1, wr);
        acc += s.l[i] * (double) s.l[i];
    }
    const double rms = std::sqrt (acc / (double) N), k = dbToGain (rmsDb) / rms;
    for (size_t i = 0; i < N; ++i) { s.l[i] *= (float) k; s.r[i] *= (float) k; }
    return s;
}

static void run (MasteringCore& c, Stereo& s, int block = 512)
{
    for (size_t i = 0; i < s.l.size(); i += (size_t) block)
    {
        const int n = (int) std::min<size_t> ((size_t) block, s.l.size() - i);
        c.process (s.l.data() + i, s.r.data() + i, n);
    }
}

// Independent 16x sinc interpolation for true-peak checking.
static double truePeak16 (const std::vector<float>& x)
{
    const int os = 16, half = 32;
    double peak = 0;
    for (size_t i = (size_t) half; i + (size_t) half < x.size(); ++i)
    {
        peak = std::max (peak, (double) std::abs (x[i]));
        if (std::abs (x[i]) < 0.5f && std::abs (x[i + 1]) < 0.5f) continue; // only check near peaks
        for (int p = 1; p < os; ++p)
        {
            const double t = (double) p / os;
            double s = 0;
            for (int k = -half + 1; k <= half; ++k)
            {
                const double d = t - k;
                const double w = 0.5 + 0.5 * std::cos (kPi * d / (half + 1));
                s += x[i + (size_t) k] * std::sin (kPi * d) / (kPi * d) * w;
            }
            peak = std::max (peak, std::abs (s));
        }
    }
    return gainToDb (peak);
}

// ---------------------------------------------------------------- tests
static void testBiquads()
{
    std::printf ("biquads\n");
    for (double fs : { 44100.0, 48000.0, 96000.0 })
        for (double g : { -12.0, -3.0, 6.0, 12.0 })
        {
            const auto c = design (FilterType::Peak, fs, 1000, 1.0, g);
            CHECK (std::abs (magnitudeDb (c, fs, 1000) - g) < 0.01, "peak gain %.2f at fs %.0f", magnitudeDb (c, fs, 1000), fs);
            CHECK (std::abs (magnitudeDb (c, fs, 30)) < 0.1, "peak far away");
            const auto ls = design (FilterType::LowShelf, fs, 100, 0.7, g);
            CHECK (std::abs (magnitudeDb (ls, fs, 20) - g) < 0.6, "low shelf plateau %.2f vs %.1f", magnitudeDb (ls, fs, 20), g);
            CHECK (std::abs (magnitudeDb (ls, fs, 5000)) < 0.05, "low shelf top");
            const auto hs = design (FilterType::HighShelf, fs, 8000, 0.7, g);
            CHECK (std::abs (magnitudeDb (hs, fs, 19000) - g) < 1.0, "high shelf plateau %.2f vs %.1f", magnitudeDb (hs, fs, 19000), g);
            CHECK (std::abs (magnitudeDb (hs, fs, 200)) < 0.05, "high shelf bottom");
        }
}

static void testProfiles()
{
    std::printf ("profiles\n");
    for (int e = 0; e < kNumEras; ++e)
        for (int g = 0; g < kNumGenres; ++g)
            for (int s = 0; s < kNumStyles; ++s)
            {
                const auto p = makeProfile (e, g, s, 1.0f);
                for (float t : p.tone) CHECK (std::abs (t) <= 6.0f, "tone limit");
                CHECK (p.width >= 0.5f && p.width <= 1.8f, "width");
                CHECK (p.glue >= 0 && p.glue <= 1, "glue");
                CHECK (p.driveDb >= 0 && p.driveDb <= 9, "drive");
                CHECK (p.suggestedLufs >= -24 && p.suggestedLufs <= -6, "target");
                const auto z = makeProfile (e, g, s, 0.0f);
                for (float t : z.tone) CHECK (t == 0.0f, "amount 0 tone");
                CHECK (z.width == 1.0f && z.glue == 0.0f && z.driveDb == 0.0f, "amount 0 neutral");
            }
    // a few sanity checks on direction
    CHECK (makeProfile (1, 3, 0, 1).tone[6] < makeProfile (0, 3, 0, 1).tone[6], "vintage has less air than modern");
    CHECK (makeProfile (0, 4, 0, 1).suggestedLufs < makeProfile (0, 3, 0, 1).suggestedLufs, "classical quieter than pop");
    CHECK (makeProfile (0, 3, 6, 1).suggestedLufs > makeProfile (0, 3, 0, 1).suggestedLufs, "Loud style is louder");
    CHECK (makeProfile (0, 3, 5, 1).width > makeProfile (0, 3, 0, 1).width, "Wide style is wider");
}

static void testLoudnessMeter()
{
    std::printf ("loudness meter\n");
    for (double fs : { 44100.0, 48000.0, 96000.0 })
    {
        // 997 Hz sine at -20 dBFS peak in both channels -> -20 LUFS (+/-0.1)
        LoudnessMeter m; m.prepare (fs);
        const double a = dbToGain (-20.0);
        for (int i = 0; i < (int) (fs * 10); ++i)
        {
            const double x = a * std::sin (2 * kPi * 997.0 * i / fs);
            m.push (x, x);
        }
        CHECK (std::abs (m.integratedLufs() + 20.0) < 0.1, "integrated %.3f at fs %.0f", m.integratedLufs(), fs);
        CHECK (std::abs (m.shortTermLufs() + 20.0) < 0.1, "short-term %.3f", m.shortTermLufs());
        CHECK (std::abs (m.momentaryLufs() + 20.0) < 0.1, "momentary %.3f", m.momentaryLufs());
    }
    // gating: 10 s at -20 then 10 s at -50 -> relative gate drops the quiet part
    {
        const double fs = 48000; LoudnessMeter m; m.prepare (fs);
        for (int i = 0; i < (int) (fs * 20); ++i)
        {
            const double a = dbToGain (i < fs * 10 ? -20.0 : -50.0);
            const double x = a * std::sin (2 * kPi * 997.0 * i / fs);
            m.push (x, x);
        }
        CHECK (std::abs (m.integratedLufs() + 20.0) < 0.2, "gated integrated %.3f", m.integratedLufs());
    }
}

static void testPassThroughAndLatency()
{
    std::printf ("pass-through and latency\n");
    for (double fs : { 44100.0, 48000.0, 96000.0, 192000.0 })
    {
        MasteringCore c; c.prepare (fs, 512); c.setParams (flatParams());
        const int D = c.latency();
        CHECK (D == std::max (8, (int) std::lround (fs * kLookaheadMs / 1000.0)) + kTpDelay, "latency value");
        Stereo s = pinkNoise (fs, 1.0, -20.0, 7);
        const Stereo in = s;
        run (c, s, 333);
        double maxErr = 0;
        for (size_t i = (size_t) D; i < s.l.size(); ++i)
        {
            maxErr = std::max (maxErr, (double) std::abs (s.l[i] - in.l[i - (size_t) D]));
            maxErr = std::max (maxErr, (double) std::abs (s.r[i] - in.r[i - (size_t) D]));
        }
        CHECK (maxErr < 1e-6, "flat settings are transparent (err %.3g, fs %.0f)", maxErr, fs);

        // impulse comes out exactly D samples later
        MasteringCore c2; c2.prepare (fs, 512); c2.setParams (flatParams());
        Stereo imp; imp.l.assign (4096, 0.0f); imp.r.assign (4096, 0.0f); imp.l[100] = 0.5f; imp.r[100] = 0.5f;
        run (c2, imp, 64);
        int at = -1; float mx = 0;
        for (int i = 0; i < 4096; ++i) if (std::abs (imp.l[(size_t) i]) > mx) { mx = std::abs (imp.l[(size_t) i]); at = i; }
        CHECK (at == 100 + D && std::abs (mx - 0.5f) < 1e-6f, "impulse at %d (want %d)", at, 100 + D);
    }
}

static void testEqApplies()
{
    std::printf ("user EQ and profile EQ\n");
    const double fs = 48000;
    for (int b = 0; b < kNumBands; ++b)
    {
        MasteringCore c; c.prepare (fs, 512);
        Params p = flatParams();
        p.ceilingDb = 0; p.bands[(size_t) b].gainDb = 6.0f;
        c.setParams (p);
        const double f = bandSpecs()[(size_t) b].type == FilterType::Peak ? bandSpecs()[(size_t) b].defFreq
                       : (b == 0 ? 30.0 : 19000.0);
        Stereo s; const size_t N = (size_t) fs; s.l.resize (N); s.r.resize (N);
        for (size_t i = 0; i < N; ++i) s.l[i] = s.r[i] = (float) (0.05 * std::sin (2 * kPi * f * (double) i / fs));
        run (c, s);
        double acc = 0; for (size_t i = N / 2; i < N; ++i) acc += s.l[i] * (double) s.l[i];
        const double got = gainToDb (std::sqrt (acc / (double) (N / 2)) / (0.05 / std::sqrt (2.0)));
        const double want = magnitudeDb (design (bandSpecs()[(size_t) b].type, fs, bandSpecs()[(size_t) b].defFreq, bandSpecs()[(size_t) b].defQ, 6.0), fs, f);
        CHECK (std::abs (got - want) < 0.15, "band %d: %.2f dB, want %.2f", b, got, want);
    }
    // EQ OFF removes the user bands
    {
        MasteringCore c; c.prepare (fs, 512);
        Params p = flatParams(); for (auto& bp : p.bands) bp.gainDb = 9.0f; p.eqOn = false;
        c.setParams (p);
        Stereo s = pinkNoise (fs, 0.5, -20, 3); const Stereo in = s; run (c, s);
        double e = 0; for (size_t i = 1000; i < s.l.size(); ++i) e = std::max (e, (double) std::abs (s.l[i] - in.l[i - (size_t) c.latency()]));
        CHECK (e < 1e-6, "EQ off is transparent (%.3g)", e);
    }
    // display curve matches what the bands do
    {
        Params p = flatParams(); p.bands[2].gainDb = -4; p.bands[2].freq = 1200;
        CHECK (std::abs (eqCurveDb (p, 1200) + 4) < 0.01, "curve");
        p.amount = 1.0f; double prof = 0; eqCurveDb (p, 15000, 48000, &prof);
        CHECK (std::abs (prof) > 0.5, "profile appears in curve (%.2f)", prof);
    }
}

static void testLimiter()
{
    std::printf ("true-peak limiter\n");
    for (double fs : { 44100.0, 48000.0, 96000.0 })
        for (double ceil : { -1.0, -0.3, -3.0 })
        {
            MasteringCore c; c.prepare (fs, 512);
            Params p = flatParams(); p.gainDb = 18.0f; p.ceilingDb = (float) ceil;
            c.setParams (p);
            Stereo s = pinkNoise (fs, 4.0, -16.0, 11);
            run (c, s, 256);
            const size_t skip = (size_t) (fs * 0.2);
            std::vector<float> l (s.l.begin() + (long) skip, s.l.end()), r (s.r.begin() + (long) skip, s.r.end());
            double sp = 0; for (size_t i = 0; i < l.size(); ++i) sp = std::max ({ sp, (double) std::abs (l[i]), (double) std::abs (r[i]) });
            const double tpk = std::max (truePeak16 (l), truePeak16 (r));
            CHECK (gainToDb (sp) <= ceil + 1e-4, "sample peak %.3f over ceiling %.1f", gainToDb (sp), ceil);
            CHECK (tpk <= ceil + 0.3, "true peak %.3f dBTP over ceiling %.1f (fs %.0f)", tpk, ceil, fs);
            CHECK (c.meters.grDb.load() > 3.0f, "limiter is working (GR %.1f)", c.meters.grDb.load());
        }
    // a single huge transient: clean, no overshoot
    {
        const double fs = 48000; MasteringCore c; c.prepare (fs, 512);
        Params p = flatParams(); p.ceilingDb = -1; c.setParams (p);
        Stereo s; s.l.assign (48000, 0.0f); s.r.assign (48000, 0.0f);
        for (int i = 10000; i < 10100; ++i) s.l[(size_t) i] = s.r[(size_t) i] = (float) (1.8 * std::sin (2 * kPi * 3000 * i / fs));
        run (c, s);
        double sp = 0; for (float v : s.l) sp = std::max (sp, (double) std::abs (v));
        CHECK (gainToDb (sp) <= -1.0 + 1e-4, "transient sample peak %.3f", gainToDb (sp));
    }
}

static void testMatch()
{
    std::printf ("loudness match\n");
    for (double target : { -14.0, -10.0, -8.0 })
    {
        const double fs = 48000; MasteringCore c; c.prepare (fs, 512);
        Params p = flatParams(); p.amount = 1.0f; p.ceilingDb = -1; p.targetLufs = (float) target;
        c.setParams (p);
        c.startMatch (0.0f);
        Stereo s = pinkNoise (fs, 25.0, -26.0, 5);
        // simple macro-dynamics: quieter verse, louder chorus
        for (size_t i = 0; i < s.l.size(); ++i)
        {
            const double t = (double) i / fs, k = std::fmod (t, 8.0) < 4.0 ? 0.6 : 1.0;
            s.l[i] *= (float) k; s.r[i] *= (float) k;
        }
        run (c, s);
        CHECK (c.getMatchState() == MasteringCore::Matching, "still matching before 30 s");
        c.stopMatch();
        CHECK (c.getMatchState() == MasteringCore::Finished, "finished");
        const float g = c.getMatchGainDb();
        p.gainDb = g; c.setParams (p); c.acknowledgeMatch();
        Stereo t = pinkNoise (fs, 16.0, -26.0, 9);
        for (size_t i = 0; i < t.l.size(); ++i)
        {
            const double tt = (double) i / fs, k = std::fmod (tt, 8.0) < 4.0 ? 0.6 : 1.0;
            t.l[i] *= (float) k; t.r[i] *= (float) k;
        }
        run (c, t);
        LoudnessMeter m; m.prepare (fs);
        for (size_t i = 0; i < t.l.size(); ++i) m.push (t.l[i], t.r[i]);
        CHECK (std::abs (m.integratedLufs() - target) < 0.8, "match to %.1f: integrated %.2f LUFS (gain %.1f dB)", target, m.integratedLufs(), g);
    }
    // auto-stop after 30 s of music
    {
        const double fs = 44100; MasteringCore c; c.prepare (fs, 512);
        Params p = flatParams(); c.setParams (p); c.startMatch (0.0f);
        Stereo s = pinkNoise (fs, 33.0, -20.0, 1);
        run (c, s);
        CHECK (c.getMatchState() == MasteringCore::Finished, "auto stop");
        CHECK (c.getMatchProgress() >= 0.999f, "progress full");
    }
}

static void testStereo()
{
    std::printf ("stereo spread and phase\n");
    const double fs = 48000;
    auto runWith = [&] (float width, float mono, Stereo s) {
        MasteringCore c; c.prepare (fs, 512);
        Params p = flatParams(); p.widthPct = width; p.monoBassHz = mono; c.setParams (p);
        run (c, s);
        return std::make_pair (s, c.meters.correlation.load());
    };
    {
        auto [s, corr] = runWith (0.0f, 0.0f, pinkNoise (fs, 1.0, -20, 2, 0.2));
        double d = 0; for (size_t i = 5000; i < s.l.size(); ++i) d = std::max (d, (double) std::abs (s.l[i] - s.r[i]));
        CHECK (d < 1e-6, "width 0 is mono (%.3g)", d);
        CHECK (corr > 0.99f, "mono correlation %.3f", corr);
    }
    {
        Stereo s = pinkNoise (fs, 1.0, -20, 4, 0.0);
        auto [o, corr] = runWith (100.0f, 0.0f, s);
        CHECK (corr > -0.2f && corr < 0.2f, "uncorrelated %.3f -> MODERATE", corr);
    }
    {
        Stereo s = pinkNoise (fs, 1.0, -20, 4, 1.0);
        for (auto& v : s.r) v = -v;
        auto [o, corr] = runWith (100.0f, 0.0f, s);
        CHECK (corr < -0.95f, "inverted %.3f -> OUT OF PHASE", corr);
    }
    {
        MasteringCore c; c.prepare (fs, 512); Params p = flatParams(); p.widthPct = 150; c.setParams (p);
        Stereo s = pinkNoise (fs, 0.5, -20, 4); run (c, s);
        CHECK (std::abs (c.meters.spreadDb.load() - 3.522f) < 0.01f, "spread readout %.3f dB", c.meters.spreadDb.load());
    }
    // mono bass: a 50 Hz side-only tone is removed, 1 kHz side tone kept
    for (double f : { 50.0, 1000.0 })
    {
        Stereo s; const size_t N = (size_t) fs; s.l.resize (N); s.r.resize (N);
        for (size_t i = 0; i < N; ++i) { const float v = (float) (0.1 * std::sin (2 * kPi * f * (double) i / fs)); s.l[i] = v; s.r[i] = -v; }
        auto [o, corr] = runWith (100.0f, 150.0f, s);
        double side = 0; for (size_t i = N / 2; i < N; ++i) { const double d = 0.5 * (o.l[i] - o.r[i]); side += d * d; }
        const double db = gainToDb (std::sqrt (side / (double) (N / 2)) / (0.1 / std::sqrt (2.0)));
        if (f < 100) CHECK (db < -20.0, "mono bass removes 50 Hz side (%.1f dB)", db);
        else         CHECK (db > -0.5, "mono bass keeps 1 kHz side (%.1f dB)", db);
    }
}

static double binDb (const std::vector<float>& x, size_t from, double f, double fs)
{
    double re = 0, im = 0;
    for (size_t i = from; i < x.size(); ++i)
    {
        const double w = 0.5 - 0.5 * std::cos (2 * kPi * (double) (i - from) / (double) (x.size() - from));
        re += x[i] * w * std::cos (2 * kPi * f * (double) i / fs);
        im += x[i] * w * std::sin (2 * kPi * f * (double) i / fs);
    }
    return 10 * std::log10 (re * re + im * im + 1e-30);
}

static void testSaturation()
{
    std::printf ("era saturation\n");
    const double fs = 48000;
    double h2[kNumEras], h3[kNumEras];
    for (int e = 0; e < kNumEras; ++e)
    {
        MasteringCore c; c.prepare (fs, 512);
        Params p = flatParams(); p.era = e; p.genre = 1; p.style = 3; p.amount = 1.0f; p.ceilingDb = 0;
        c.setParams (p);
        Stereo s; const size_t N = (size_t) fs; s.l.resize (N); s.r.resize (N);
        for (size_t i = 0; i < N; ++i) s.l[i] = s.r[i] = (float) (0.3 * std::sin (2 * kPi * 1000.0 * (double) i / fs));
        run (c, s);
        const double f1 = binDb (s.l, N / 2, 1000, fs);
        h2[e] = binDb (s.l, N / 2, 2000, fs) - f1;
        h3[e] = binDb (s.l, N / 2, 3000, fs) - f1;
    }
    for (int e = 0; e < kNumEras; ++e) std::printf ("    %-8s H2 %6.1f dB  H3 %6.1f dB\n", eraName (e), h2[e], h3[e]);
    CHECK (h2[1] > h3[1], "Vintage (tube) is mostly 2nd harmonic (H2 %.1f, H3 %.1f dB)", h2[1], h3[1]);
    CHECK (h3[2] > h2[2], "70s (tape) is mostly 3rd harmonic (H2 %.1f, H3 %.1f dB)", h2[2], h3[2]);
    CHECK (h3[0] < h3[2] && h3[0] < h3[3], "Modern is the cleanest (H3 %.1f vs %.1f / %.1f)", h3[0], h3[2], h3[3]);
    CHECK (h2[1] < -25 && h3[2] < -25, "colour stays subtle (H2 %.1f, H3 %.1f)", h2[1], h3[2]);
}

static void testGlue()
{
    std::printf ("glue compressor\n");
    const double fs = 48000;
    for (double level : { -30.0, -18.0, -10.0 })
    {
        MasteringCore c; c.prepare (fs, 512);
        Params p = flatParams(); p.era = 3; p.genre = 0; p.style = 2; p.amount = 1.0f; p.ceilingDb = 0; // a high-glue profile
        c.setParams (p);
        Stereo s = pinkNoise (fs, 6.0, level, 21);
        for (size_t i = 0; i < s.l.size(); ++i) // drum-like bursts so there is something to glue
        {
            const double t = std::fmod ((double) i / fs, 0.5), k = 0.5 + 1.5 * std::exp (-t * 12.0);
            s.l[i] *= (float) k; s.r[i] *= (float) k;
        }
        float mx = 0;
        for (size_t i = 0; i < s.l.size(); i += 512)
        {
            c.process (s.l.data() + i, s.r.data() + i, (int) std::min<size_t> (512, s.l.size() - i));
            if (i > (size_t) (fs * 3)) mx = std::max (mx, c.meters.glueGrDb.load());
        }
        CHECK (mx > 0.3f && mx < 4.0f, "glue gain reduction %.2f dB at %.0f dBFS (level independent, gentle)", mx, level);
    }
}

static void testBypass()
{
    std::printf ("bypass\n");
    const double fs = 48000; MasteringCore c; c.prepare (fs, 512);
    Params p; p.gainDb = 10; p.bands[3].gainDb = 6; p.widthPct = 160; p.bypass = true;
    c.setParams (p);
    Stereo s = pinkNoise (fs, 1.0, -20, 8); const Stereo in = s; run (c, s);
    double e = 0; for (size_t i = 2000; i < s.l.size(); ++i) e = std::max (e, (double) std::abs (s.l[i] - in.l[i - (size_t) c.latency()]));
    CHECK (e < 1e-6, "bypass passes the dry signal, latency matched (%.3g)", e);
}

static void testStability()
{
    std::printf ("stability\n");
    std::mt19937 rng (42);
    for (double fs : { 22050.0, 44100.0, 88200.0, 192000.0 })
        for (int trial = 0; trial < 12; ++trial)
        {
            MasteringCore c; c.prepare (fs, 2048);
            Params p;
            p.era = (int) (rng() % kNumEras); p.genre = (int) (rng() % kNumGenres); p.style = (int) (rng() % kNumStyles);
            p.amount = 1.5f;
            for (int b = 0; b < kNumBands; ++b)
            {
                const auto& sp = bandSpecs()[(size_t) b];
                p.bands[(size_t) b].freq = (trial & 1) ? sp.maxFreq : sp.minFreq;
                p.bands[(size_t) b].q = (trial & 2) ? kMaxQ : kMinQ;
                p.bands[(size_t) b].gainDb = (trial & 4) ? kMaxBandGainDb : -kMaxBandGainDb;
            }
            p.widthPct = 200; p.monoBassHz = 300; p.gainDb = 24; p.ceilingDb = -0.1f;
            c.setParams (p);
            Stereo s = pinkNoise (fs, 1.0, -6, (unsigned) trial);
            // parameter jumps mid-stream
            for (size_t i = 0; i < s.l.size(); i += 1024)
            {
                if (i == s.l.size() / 2) { p.era = (p.era + 1) % kNumEras; p.bands[3].freq = 900; p.gainDb = -12; c.setParams (p); }
                c.process (s.l.data() + i, s.r.data() + i, (int) std::min<size_t> (1024, s.l.size() - i));
            }
            bool ok = true; double pk = 0;
            for (size_t i = 0; i < s.l.size(); ++i)
            {
                ok &= std::isfinite (s.l[i]) && std::isfinite (s.r[i]);
                pk = std::max ({ pk, (double) std::abs (s.l[i]), (double) std::abs (s.r[i]) });
            }
            CHECK (ok, "finite output fs %.0f trial %d", fs, trial);
            CHECK (gainToDb (pk) <= -0.1 + 1e-4, "ceiling held at extremes (%.3f)", gainToDb (pk));
        }
}

int main()
{
    testBiquads();
    testProfiles();
    testLoudnessMeter();
    testPassThroughAndLatency();
    testEqApplies();
    testLimiter();
    testMatch();
    testStereo();
    testSaturation();
    testGlue();
    testBypass();
    testStability();
    std::printf ("\n%d checks, %d failures\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
