// Keystone mastering suite by Humble Bexar Audio
// DSP core: plain C++17, no JUCE dependency, so it can be tested on its own.
//
// Signal flow (per stereo sample):
//   input -> profile tone EQ (Era + Genre + Style, scaled by Amount)
//         -> user EQ (7 bands: freq / Q / gain)
//         -> glue compressor (profile driven)
//         -> era saturation (profile driven)
//         -> stereo spread (M/S width + mono bass)
//         -> loudness gain (manual, or set by MATCH)
//         -> true-peak lookahead limiter (ceiling)
//         -> output (+ meters: LUFS M/S/I, true peak, GR, correlation, vectorscope)
#pragma once

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <vector>

// Exact float compares here are intentional (smoothers snap to their targets), and indices are small.
#if defined(__GNUC__)
 #pragma GCC diagnostic push
 #pragma GCC diagnostic ignored "-Wsign-conversion"
 #pragma GCC diagnostic ignored "-Wfloat-equal"
#endif

namespace keystone
{
constexpr double kPi = 3.14159265358979323846;
constexpr int kNumBands = 7;
constexpr int kNumEras = 4;
constexpr int kNumGenres = 7;
constexpr int kNumStyles = 7;

// ---------------------------------------------------------------- tuning
constexpr double kLookaheadMs     = 1.5;   // limiter lookahead
constexpr double kLimReleaseMs    = 100.0; // limiter release
constexpr double kGlueAboveAvgDb  = 3.0;   // glue threshold sits this far above the music's 2 s average
constexpr double kGlueLongMs      = 2000.0;
constexpr double kGlueKneeDb      = 10.0;
constexpr double kGlueReleaseMs   = 250.0;
constexpr double kGlueMaxGrDb     = 6.0;
constexpr double kCorrTimeMs      = 300.0; // correlation / spread meter averaging
constexpr double kMatchMaxSeconds = 30.0;  // MATCH stops itself after this much music
constexpr int    kTpPhases        = 8;     // true-peak oversampling
constexpr int    kTpTapsPerPhase  = 24;
constexpr int    kTpDelay         = 12;    // detector delay in input samples (191/16 ≈ 11.94)
constexpr double kTpSafetyDb      = 0.1;   // extra margin for content right at Nyquist
constexpr int    kScopeSize       = 4096;  // vectorscope ring (sample pairs)

inline double dbToGain (double db) { return std::pow (10.0, db / 20.0); }
inline double gainToDb (double g)  { return 20.0 * std::log10 (std::max (g, 1.0e-12)); }

// ---------------------------------------------------------------- names
inline const char* eraName (int i)
{
    static const char* n[] = { "Modern", "Vintage", "70s", "90s" };
    return n[std::clamp (i, 0, kNumEras - 1)];
}
inline const char* genreName (int i)
{
    static const char* n[] = { "Rock", "Grunge", "Country", "Pop", "Classical", "R&B", "Jazz" };
    return n[std::clamp (i, 0, kNumGenres - 1)];
}
inline const char* styleName (int i)
{
    static const char* n[] = { "Universal", "Clear", "Punch", "Warm", "Cinematic", "Wide", "Loud" };
    return n[std::clamp (i, 0, kNumStyles - 1)];
}

// ---------------------------------------------------------------- bands
enum class FilterType { Peak, LowShelf, HighShelf };

struct BandSpec
{
    const char* name;
    const char* shortName;
    FilterType type;
    float defFreq, minFreq, maxFreq;
    float defQ;
};

inline const std::array<BandSpec, kNumBands>& bandSpecs()
{
    static const std::array<BandSpec, kNumBands> s { {
        { "Low",        "LOW",      FilterType::LowShelf,  80.0f,    20.0f,  400.0f, 0.7f },
        { "Low Mids",   "LOW MID",  FilterType::Peak,      250.0f,   80.0f,  1000.0f, 0.9f },
        { "Mids",       "MID",      FilterType::Peak,      800.0f,   250.0f, 3000.0f, 0.9f },
        { "High Mids",  "HIGH MID", FilterType::Peak,      2500.0f,  800.0f, 6000.0f, 0.9f },
        { "Presence",   "PRESENCE", FilterType::Peak,      5000.0f,  2000.0f, 10000.0f, 0.9f },
        { "Brightness", "BRIGHT",   FilterType::Peak,      9000.0f,  4000.0f, 16000.0f, 0.9f },
        { "Air",        "AIR",      FilterType::HighShelf, 15000.0f, 6000.0f, 22000.0f, 0.7f },
    } };
    return s;
}
constexpr float kMinQ = 0.2f, kMaxQ = 4.0f, kMaxBandGainDb = 12.0f;
constexpr float kProfileQ = 0.6f; // the profile layer uses broad, gentle bands

// ---------------------------------------------------------------- profiles
// Saturation flavours, one per era.
enum class SatType { Clean = 0, Tube = 1, Tape = 2, Console = 3 };

struct ProfilePart
{
    std::array<float, kNumBands> tone; // dB at each band's default frequency
    float width;      // multiplier on the stereo width
    float glue;       // 0..1 glue compression amount
    float driveDb;    // saturation drive
    float targetLufs; // genre: absolute target. era/style: offset in LU
    float monoBassHz; // mono bass suggestion (0 = none)
    float glueAttackMs;
};

inline const ProfilePart& eraPart (int i)
{
    static const ProfilePart p[kNumEras] = {
        // tone: Low  LoMid  Mid  HiMid Pres  Brt   Air     width glue drive tgt  mono atk
        { {  0.5f,  0.0f,  0.0f, 0.0f, 0.3f, 0.5f,  1.0f }, 1.05f, 0.30f, 0.5f,  0.5f, 0.0f, 30.0f }, // Modern
        { {  0.5f,  1.0f,  0.5f, 0.0f, -0.5f, -1.5f, -2.5f }, 0.85f, 0.35f, 3.0f, -3.0f, 0.0f, 40.0f }, // Vintage
        { {  1.0f,  1.5f,  0.0f, -0.5f, -0.5f, -1.0f, -1.5f }, 0.95f, 0.35f, 2.5f, -2.0f, 0.0f, 35.0f }, // 70s
        { {  1.5f,  -0.5f, -1.0f, 0.5f, 1.0f, 1.0f,  0.5f }, 1.00f, 0.45f, 1.5f,  0.5f, 0.0f, 20.0f }, // 90s
    };
    return p[std::clamp (i, 0, kNumEras - 1)];
}

inline SatType eraSatType (int i)
{
    static const SatType t[kNumEras] = { SatType::Clean, SatType::Tube, SatType::Tape, SatType::Console };
    return t[std::clamp (i, 0, kNumEras - 1)];
}

inline const ProfilePart& genrePart (int i)
{
    static const ProfilePart p[kNumGenres] = {
        { {  1.0f, -0.5f,  0.5f,  1.0f,  1.0f,  0.5f,  0.0f }, 1.05f, 0.30f, 1.0f,  -9.5f, 100.0f, 30.0f }, // Rock
        { {  1.5f,  1.0f,  0.5f,  1.5f, -0.5f, -1.0f, -1.5f }, 1.00f, 0.35f, 2.5f,  -9.0f, 100.0f, 25.0f }, // Grunge
        { {  0.0f, -1.0f,  0.5f,  1.0f,  1.5f,  1.0f,  1.0f }, 1.05f, 0.20f, 0.5f, -11.0f,  80.0f, 30.0f }, // Country
        { {  1.5f, -1.0f, -0.5f,  0.5f,  1.0f,  1.5f,  2.0f }, 1.10f, 0.30f, 0.5f,  -9.0f, 100.0f, 30.0f }, // Pop
        { {  0.0f,  0.0f,  0.0f,  0.0f,  0.0f,  0.5f,  0.5f }, 1.00f, 0.05f, 0.0f, -18.0f,   0.0f, 50.0f }, // Classical
        { {  2.0f,  0.5f, -1.0f,  0.0f,  0.5f,  1.0f,  1.5f }, 1.10f, 0.25f, 1.0f, -10.0f, 120.0f, 30.0f }, // R&B
        { {  0.5f,  1.0f,  0.0f, -0.5f, -0.5f,  0.0f,  0.5f }, 1.00f, 0.10f, 0.5f, -16.0f,   0.0f, 40.0f }, // Jazz
    };
    return p[std::clamp (i, 0, kNumGenres - 1)];
}

inline const ProfilePart& stylePart (int i)
{
    static const ProfilePart p[kNumStyles] = {
        { {  0.0f,  0.0f,  0.0f,  0.0f,  0.0f,  0.0f,  0.0f }, 1.00f, 0.00f, 0.0f,  0.0f,   0.0f, 30.0f }, // Universal
        { { -0.5f, -1.0f,  0.0f,  0.5f,  1.0f,  1.0f,  1.0f }, 1.00f, 0.00f, -0.5f, 0.0f,  80.0f, 30.0f }, // Clear
        { {  1.5f, -0.5f,  0.5f,  1.0f,  0.0f,  0.0f,  0.0f }, 1.00f, 0.15f, 0.5f,  0.5f,   0.0f, 60.0f }, // Punch
        { {  1.0f,  1.0f,  0.0f, -0.5f, -1.0f, -1.0f, -0.5f }, 0.95f, 0.05f, 1.5f,  0.0f,   0.0f, 35.0f }, // Warm
        { {  2.0f, -0.5f, -0.5f,  0.0f,  0.0f,  1.0f,  1.5f }, 1.25f, 0.05f, 0.0f, -2.0f,   0.0f, 40.0f }, // Cinematic
        { {  0.0f,  0.0f,  0.0f,  0.0f,  0.5f,  0.5f,  1.0f }, 1.35f, 0.00f, 0.0f,  0.0f, 120.0f, 30.0f }, // Wide
        { {  0.5f,  0.0f,  0.0f,  0.5f,  0.5f,  0.5f,  0.5f }, 1.00f, 0.20f, 1.5f,  2.0f,   0.0f, 20.0f }, // Loud
    };
    return p[std::clamp (i, 0, kNumStyles - 1)];
}

// What a full Era + Genre + Style choice adds up to, at a given Amount (0..1.5).
struct Profile
{
    std::array<float, kNumBands> tone {};
    float width = 1.0f, glue = 0.0f, driveDb = 0.0f, monoBassHz = 0.0f, glueAttackMs = 30.0f;
    float suggestedLufs = -10.0f;
    SatType sat = SatType::Clean;
};

inline Profile makeProfile (int era, int genre, int style, float amount)
{
    const auto& e = eraPart (era);
    const auto& g = genrePart (genre);
    const auto& s = stylePart (style);
    Profile p;
    amount = std::clamp (amount, 0.0f, 1.5f);
    for (int b = 0; b < kNumBands; ++b)
        p.tone[b] = std::clamp (e.tone[b] + g.tone[b] + s.tone[b], -6.0f, 6.0f) * amount;
    p.width        = std::pow (std::clamp (e.width * g.width * s.width, 0.5f, 1.8f), amount);
    p.glue         = std::clamp ((e.glue + g.glue + s.glue) * amount, 0.0f, 1.0f);
    p.driveDb      = std::clamp ((e.driveDb + g.driveDb + s.driveDb) * amount, 0.0f, 9.0f);
    p.monoBassHz   = std::max (g.monoBassHz, s.monoBassHz);
    p.glueAttackMs = std::max ({ e.glueAttackMs, g.glueAttackMs, s.glueAttackMs });
    p.suggestedLufs = std::clamp (g.targetLufs + e.targetLufs + s.targetLufs, -24.0f, -6.0f);
    p.sat          = eraSatType (era);
    return p;
}

// ---------------------------------------------------------------- biquad
struct Coeffs { double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0; };

inline Coeffs design (FilterType t, double fs, double f, double q, double gainDb)
{
    f = std::clamp (f, 10.0, 0.45 * fs);
    q = std::clamp (q, 0.05, 20.0);
    const double A = std::pow (10.0, gainDb / 40.0);
    const double w0 = 2.0 * kPi * f / fs;
    const double cw = std::cos (w0), sw = std::sin (w0);
    const double alpha = sw / (2.0 * q);
    double b0, b1, b2, a0, a1, a2;
    switch (t)
    {
        case FilterType::Peak:
            b0 = 1 + alpha * A; b1 = -2 * cw; b2 = 1 - alpha * A;
            a0 = 1 + alpha / A; a1 = -2 * cw; a2 = 1 - alpha / A;
            break;
        case FilterType::LowShelf:
        {
            const double sa = 2 * std::sqrt (A) * alpha;
            b0 = A * ((A + 1) - (A - 1) * cw + sa);
            b1 = 2 * A * ((A - 1) - (A + 1) * cw);
            b2 = A * ((A + 1) - (A - 1) * cw - sa);
            a0 = (A + 1) + (A - 1) * cw + sa;
            a1 = -2 * ((A - 1) + (A + 1) * cw);
            a2 = (A + 1) + (A - 1) * cw - sa;
            break;
        }
        case FilterType::HighShelf:
        default:
        {
            const double sa = 2 * std::sqrt (A) * alpha;
            b0 = A * ((A + 1) + (A - 1) * cw + sa);
            b1 = -2 * A * ((A - 1) + (A + 1) * cw);
            b2 = A * ((A + 1) + (A - 1) * cw - sa);
            a0 = (A + 1) - (A - 1) * cw + sa;
            a1 = 2 * ((A - 1) - (A + 1) * cw);
            a2 = (A + 1) - (A - 1) * cw - sa;
            break;
        }
    }
    Coeffs c;
    c.b0 = b0 / a0; c.b1 = b1 / a0; c.b2 = b2 / a0; c.a1 = a1 / a0; c.a2 = a2 / a0;
    return c;
}

inline Coeffs designHighPass (double fs, double f, double q = 0.7071)
{
    f = std::clamp (f, 5.0, 0.45 * fs);
    const double w0 = 2.0 * kPi * f / fs, cw = std::cos (w0), alpha = std::sin (w0) / (2.0 * q);
    const double a0 = 1 + alpha;
    Coeffs c;
    c.b0 = (1 + cw) / 2 / a0; c.b1 = -(1 + cw) / a0; c.b2 = (1 + cw) / 2 / a0;
    c.a1 = -2 * cw / a0; c.a2 = (1 - alpha) / a0;
    return c;
}

// |H| in dB at frequency f for a coefficient set.
inline double magnitudeDb (const Coeffs& c, double fs, double f)
{
    const double w = 2.0 * kPi * f / fs;
    const double c1 = std::cos (w), s1 = std::sin (w), c2 = std::cos (2 * w), s2 = std::sin (2 * w);
    const double nr = c.b0 + c.b1 * c1 + c.b2 * c2, ni = -(c.b1 * s1 + c.b2 * s2);
    const double dr = 1 + c.a1 * c1 + c.a2 * c2,   di = -(c.a1 * s1 + c.a2 * s2);
    const double num = nr * nr + ni * ni, den = dr * dr + di * di;
    return 10.0 * std::log10 (std::max (num, 1e-30) / std::max (den, 1e-30));
}

struct Biquad
{
    Coeffs c;
    double z1 = 0, z2 = 0;
    void reset() { z1 = z2 = 0; }
    inline double process (double x)
    {
        const double y = c.b0 * x + z1;
        z1 = c.b1 * x - c.a1 * y + z2;
        z2 = c.b2 * x - c.a2 * y;
        return y;
    }
};

// ---------------------------------------------------------------- parameters
struct BandParams { float freq = 1000, q = 0.7f, gainDb = 0; };

struct Params
{
    int era = 0, genre = 3, style = 0;
    float amount = 1.0f;               // 0..1.5
    std::array<BandParams, kNumBands> bands {};
    bool eqOn = true;
    float widthPct = 100.0f;           // 0..200
    float monoBassHz = 0.0f;           // < 20 = off
    float targetLufs = -10.0f;
    float gainDb = 0.0f;               // loudness drive into the limiter
    float ceilingDb = -1.0f;           // dBTP
    bool bypass = false;

    Params()
    {
        for (int b = 0; b < kNumBands; ++b)
        {
            bands[b].freq = bandSpecs()[b].defFreq;
            bands[b].q    = bandSpecs()[b].defQ;
        }
    }
};

// Total EQ curve (profile + user) for display.
inline double eqCurveDb (const Params& p, double f, double fs = 48000.0, double* profileOnly = nullptr)
{
    const auto prof = makeProfile (p.era, p.genre, p.style, p.amount);
    double prf = 0, usr = 0;
    for (int b = 0; b < kNumBands; ++b)
    {
        const auto& s = bandSpecs()[b];
        if (std::abs (prof.tone[b]) > 1e-4f)
            prf += magnitudeDb (design (s.type, fs, s.defFreq, kProfileQ, prof.tone[b]), fs, f);
        if (p.eqOn && std::abs (p.bands[b].gainDb) > 1e-4f)
            usr += magnitudeDb (design (s.type, fs, p.bands[b].freq, p.bands[b].q, p.bands[b].gainDb), fs, f);
    }
    if (profileOnly) *profileOnly = prf;
    return prf + usr;
}

// ---------------------------------------------------------------- loudness (ITU-R BS.1770-4 / EBU R128)
class LoudnessMeter
{
public:
    void prepare (double fs)
    {
        sampleRate = fs;
        // K-weighting stage 1: high shelf
        {
            const double f0 = 1681.974450955533, G = 3.999843853973347, Q = 0.7071752369554196;
            const double K = std::tan (kPi * f0 / fs), Vh = std::pow (10.0, G / 20.0);
            const double Vb = std::pow (Vh, 0.4996667741545416), a0 = 1.0 + K / Q + K * K;
            shelf.b0 = (Vh + Vb * K / Q + K * K) / a0;
            shelf.b1 = 2.0 * (K * K - Vh) / a0;
            shelf.b2 = (Vh - Vb * K / Q + K * K) / a0;
            shelf.a1 = 2.0 * (K * K - 1.0) / a0;
            shelf.a2 = (1.0 - K / Q + K * K) / a0;
        }
        // stage 2: high pass
        {
            const double f0 = 38.13547087602444, Q = 0.5003270373238773;
            const double K = std::tan (kPi * f0 / fs), a0 = 1.0 + K / Q + K * K;
            hp.b0 = 1.0; hp.b1 = -2.0; hp.b2 = 1.0;
            hp.a1 = 2.0 * (K * K - 1.0) / a0;
            hp.a2 = (1.0 - K / Q + K * K) / a0;
        }
        stepLen = std::max (1, (int) std::lround (fs * 0.1));
        for (auto& ch : filt) { ch[0] = shelf; ch[1] = hp; }
        reset();
    }

    void reset()
    {
        for (auto& f : filt) for (auto& b : f) b.reset();
        stepAcc = 0; stepCount = 0;
        steps.fill (0.0); stepsWritten = 0; stepPos = 0;
        resetIntegrated();
        momentary = shortTerm = -100.0;
    }

    void resetIntegrated()
    {
        histCount.fill (0); histPower.fill (0.0);
        integrated = -100.0;
    }

    // Feed one stereo sample. Returns true when a new 100 ms step has completed.
    inline bool push (double l, double r)
    {
        const double kl = filt[0][1].process (filt[0][0].process (l));
        const double kr = filt[1][1].process (filt[1][0].process (r));
        stepAcc += kl * kl + kr * kr;
        if (++stepCount < stepLen) return false;
        steps[(size_t) stepPos] = stepAcc / stepCount;
        stepPos = (stepPos + 1) % kSteps;
        ++stepsWritten;
        stepAcc = 0; stepCount = 0;
        momentary = toLufs (meanOfLast (4));
        shortTerm = toLufs (meanOfLast (30));
        if (stepsWritten >= 4) addGatingBlock (meanOfLast (4));
        return true;
    }

    double momentaryLufs() const  { return momentary; }
    double shortTermLufs() const  { return shortTerm; }
    double integratedLufs() const { return integrated; }
    bool hasIntegrated() const    { return integrated > -99.0; }

    static double toLufs (double power) { return power > 1e-15 ? -0.691 + 10.0 * std::log10 (power) : -100.0; }

    // shorter-than-full window handling during the first seconds
    double meanOfLast (int n) const
    {
        const int avail = (int) std::min<long long> (stepsWritten, kSteps);
        n = std::min (n, avail);
        if (n <= 0) return 0.0;
        double s = 0;
        for (int i = 1; i <= n; ++i) s += steps[(size_t) ((stepPos - i + kSteps) % kSteps)];
        return s / n;
    }

private:
    void addGatingBlock (double power)
    {
        const double l = toLufs (power);
        if (l < -70.0) return;
        const int bin = std::clamp ((int) std::floor ((l - kHistMin) / kHistStep), 0, kHistBins - 1);
        histCount[(size_t) bin] += 1;
        histPower[(size_t) bin] += power;
        // absolute-gated mean
        double sumP = 0; long long n = 0;
        for (int i = 0; i < kHistBins; ++i) { sumP += histPower[(size_t) i]; n += histCount[(size_t) i]; }
        if (n == 0) return;
        const double relGate = toLufs (sumP / (double) n) - 10.0;
        const int firstBin = std::clamp ((int) std::floor ((relGate - kHistMin) / kHistStep), 0, kHistBins - 1);
        sumP = 0; n = 0;
        for (int i = firstBin; i < kHistBins; ++i) { sumP += histPower[(size_t) i]; n += histCount[(size_t) i]; }
        integrated = n > 0 ? toLufs (sumP / (double) n) : -100.0;
    }

    struct KFilter
    {
        double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
        void reset() { z1 = z2 = 0; }
        inline double process (double x)
        {
            const double y = b0 * x + z1;
            z1 = b1 * x - a1 * y + z2;
            z2 = b2 * x - a2 * y;
            return y;
        }
    };

    static constexpr int kSteps = 30;
    static constexpr double kHistMin = -70.0, kHistStep = 0.05;
    static constexpr int kHistBins = 1800; // -70 .. +20 LUFS

    double sampleRate = 48000;
    KFilter shelf, hp;
    std::array<std::array<KFilter, 2>, 2> filt {};
    int stepLen = 4800, stepCount = 0;
    double stepAcc = 0;
    std::array<double, kSteps> steps {};
    long long stepsWritten = 0;
    int stepPos = 0;
    std::array<long long, kHistBins> histCount {};
    std::array<double, kHistBins> histPower {};
    double momentary = -100, shortTerm = -100, integrated = -100;
};

// ---------------------------------------------------------------- true-peak 8x interpolator
class TruePeakDetector
{
public:
    TruePeakDetector()
    {
        // Hann-windowed sinc with its cutoff at the original Nyquist, 192 taps, each phase normalised
        // to unity DC gain. Flat to about 0.43 fs; near Nyquist it reads a little high, never low.
        const int N = kTpPhases * kTpTapsPerPhase;
        const double c = (N - 1) / 2.0, fc = 1.0 / (2.0 * kTpPhases);
        std::array<double, kTpPhases * kTpTapsPerPhase> h {};
        for (int n = 0; n < N; ++n)
        {
            const double t = n - c;
            const double sinc = std::abs (t) < 1e-9 ? 2 * fc : std::sin (2 * kPi * fc * t) / (kPi * t);
            const double w = 0.5 - 0.5 * std::cos (2 * kPi * (n + 1) / (N + 1));
            h[(size_t) n] = sinc * w;
        }
        for (int p = 0; p < kTpPhases; ++p)
        {
            double s = 0;
            for (int k = 0; k < kTpTapsPerPhase; ++k) s += h[(size_t) (k * kTpPhases + p)];
            for (int k = 0; k < kTpTapsPerPhase; ++k) taps[p][k] = h[(size_t) (k * kTpPhases + p)] / s;
        }
        reset();
    }
    void reset() { hist.fill (0.0); pos = 0; }

    // Push one sample; returns the largest |value| among the 8 interpolated points
    // and the sample kTpDelay samples ago. Aligned to time (now - kTpDelay).
    inline double push (double x)
    {
        pos = (pos + 1) % kTpTapsPerPhase;
        hist[(size_t) pos] = x;
        double peak = std::abs (hist[(size_t) ((pos - kTpDelay + kTpTapsPerPhase * 4) % kTpTapsPerPhase)]);
        for (int p = 0; p < kTpPhases; ++p)
        {
            double s = 0;
            for (int k = 0; k < kTpTapsPerPhase; ++k)
                s += taps[p][k] * hist[(size_t) ((pos - k + kTpTapsPerPhase) % kTpTapsPerPhase)];
            peak = std::max (peak, std::abs (s));
        }
        return peak;
    }

private:
    double taps[kTpPhases][kTpTapsPerPhase] {};
    std::array<double, kTpTapsPerPhase> hist {};
    int pos = 0;
};

// ---------------------------------------------------------------- the processor
class MasteringCore
{
public:
    enum MatchState { Idle = 0, Matching = 1, Finished = 2 };

    // ---- meters (written by the audio thread, read by the UI)
    struct Meters
    {
        std::atomic<float> momentary { -100 }, shortTerm { -100 }, integrated { -100 };
        std::atomic<float> truePeakDb { -100 }, truePeakMaxDb { -100 };
        std::atomic<float> grDb { 0 }, glueGrDb { 0 };
        std::atomic<float> correlation { 1 }, sideMidDb { -100 };
        std::atomic<float> peakL { -100 }, peakR { -100 };
        std::atomic<bool>  silent { true };
        std::atomic<float> spreadDb { 0 }; // the width setting in dB (side gain)
    } meters;

    // ---- vectorscope ring (output L/R)
    std::array<std::atomic<float>, kScopeSize> scopeL {}, scopeR {};
    std::atomic<int> scopeWrite { 0 };

    void prepare (double fs, int /*maxBlock*/)
    {
        sampleRate = fs;
        lookahead = std::max (8, (int) std::lround (fs * kLookaheadMs / 1000.0));
        holdLen = lookahead + 2;
        latencySamples = lookahead + kTpDelay;
        delayLen = latencySamples + 1;
        for (auto& d : delay) d.assign ((size_t) delayLen, 0.0);
        for (auto& d : dryDelay) d.assign ((size_t) delayLen, 0.0);
        avgBuf.assign ((size_t) lookahead, 1.0);
        holdVal.assign ((size_t) holdLen + 1, 1.0);
        holdIdx.assign ((size_t) holdLen + 1, 0);
        loud.prepare (fs);
        for (auto& b : dcBlock) b.c = designHighPass (fs, 5.0);
        tpSafety = dbToGain (kTpSafetyDb);
        relCoef = 1.0 - std::exp (-1.0 / (kLimReleaseMs * 0.001 * fs));
        corrCoef = 1.0 - std::exp (-1.0 / (kCorrTimeMs * 0.001 * fs));
        smoothCoef = 1.0 - std::exp (-1.0 / (0.02 * fs));
        blockCoef = 1.0 - std::exp (-(double) kSub / (0.05 * fs));
        peakDecay = std::exp (-1.0 / (0.3 * fs));
        glueRelCoef = 1.0 - std::exp (-1.0 / (kGlueReleaseMs * 0.001 * fs));
        glueLongCoef = 1.0 - std::exp (-1.0 / (kGlueLongMs * 0.001 * fs));
        reset();
    }

    int latency() const { return latencySamples; }
    double getSampleRate() const { return sampleRate; }

    void reset()
    {
        for (auto& ch : profileEq) for (auto& b : ch) b.reset();
        for (auto& ch : userEq) for (auto& b : ch) b.reset();
        for (auto& b : monoHp) b.reset();
        for (auto& b : dcBlock) b.reset();
        bypassMix = p.bypass ? 1.0 : 0.0;
        for (auto& d : delay) std::fill (d.begin(), d.end(), 0.0);
        for (auto& d : dryDelay) std::fill (d.begin(), d.end(), 0.0);
        for (auto& t : tp) t.reset();
        for (auto& t : tpOut) t.reset();
        std::fill (avgBuf.begin(), avgBuf.end(), 1.0);
        avgSum = (double) lookahead; avgPos = 0;
        qHead = qTail = 0; sampleIndex = 0;
        relEnv = 1.0;
        delayPos = 0;
        glueEnv = 0; glueGain = 1; glueLong = 1e-3;
        cLR = 0; cLL = 0; cRR = 0; cMM = 0; cSS = 0;
        pkL = pkR = 0; tpHold = 0;
        loud.reset();
        firstBlock = true;
    }

    void resetIntegrated() { resetIntegratedRequest.store (true); }

    // ---- MATCH (loudness learn)
    // currentGainDb: the GAIN parameter now, which MATCH starts from.
    void startMatch (float currentGainDb)
    {
        matchGainDb.store (std::clamp (currentGainDb, -12.0f, 24.0f));
        matchProgress.store (0);
        matchStartRequest.store (true);
        matchState.store (Matching);
    }
    void stopMatch()   { int e = Matching; matchState.compare_exchange_strong (e, Finished); }
    void acknowledgeMatch() { int e = Finished; matchState.compare_exchange_strong (e, Idle); }
    int  getMatchState() const { return matchState.load(); }
    float getMatchGainDb() const { return matchGainDb.load(); }
    float getMatchProgress() const { return matchProgress.load(); } // 0..1

    void setParams (const Params& np) { p = np; }
    const Params& params() const { return p; }

    // In-place stereo processing.
    void process (float* L, float* R, int n)
    {
        if (resetIntegratedRequest.exchange (false)) { loud.resetIntegrated(); tpHold = 0; }
        if (matchStartRequest.exchange (false)) beginMatch();

        const Profile prof = makeProfile (p.era, p.genre, p.style, p.amount);
        updateTargets (prof);
        if (firstBlock) { snapSmoothers(); firstBlock = false; }

        for (int start = 0; start < n; start += kSub)
        {
            const int len = std::min (kSub, n - start);
            stepSmoothers();
            for (int i = start; i < start + len; ++i)
            {
                double l = L[i], r = R[i];
                const double dl = l, dr = r;
                processSample (l, r);
                // bypass crossfade against the latency-matched dry signal
                const double bt = p.bypass ? 1.0 : 0.0;
                bypassMix += (bt - bypassMix) * smoothCoef;
                if (std::abs (bypassMix - bt) < 1e-6) bypassMix = bt;
                const size_t dp = (size_t) delayPos, rp = (size_t) ((delayPos + 1) % delayLen);
                dryDelay[0][dp] = dl; dryDelay[1][dp] = dr;
                const double ddl = dryDelay[0][rp], ddr = dryDelay[1][rp];
                delayPos = (delayPos + 1) % delayLen;
                if (bypassMix > 0.0)
                {
                    l = l + (ddl - l) * bypassMix;
                    r = r + (ddr - r) * bypassMix;
                }
                L[i] = (float) l; R[i] = (float) r;
                meterSample (l, r);
            }
        }
        publishMeters();
    }

private:
    static constexpr int kSub = 32;

    // ---------------- smoothing of continuous parameters
    struct Smoothed { double cur = 0, tgt = 0; };
    std::array<Smoothed, kNumBands> profGain, userFreq, userQ, userGain;
    Smoothed width, monoHz, glueAmt, driveDb, gain, ceiling, glueAtk;
    SatType curSat = SatType::Clean, wantSat = SatType::Clean;

    void updateTargets (const Profile& prof)
    {
        for (int b = 0; b < kNumBands; ++b)
        {
            profGain[b].tgt = prof.tone[b];
            userFreq[b].tgt = std::clamp ((double) p.bands[b].freq, (double) bandSpecs()[b].minFreq, (double) bandSpecs()[b].maxFreq);
            userQ[b].tgt    = std::clamp ((double) p.bands[b].q, (double) kMinQ, (double) kMaxQ);
            userGain[b].tgt = p.eqOn ? std::clamp ((double) p.bands[b].gainDb, -(double) kMaxBandGainDb, (double) kMaxBandGainDb) : 0.0;
        }
        width.tgt   = std::clamp (p.widthPct / 100.0, 0.0, 2.0) * prof.width;
        width.tgt   = std::min (width.tgt, 2.5);
        monoHz.tgt  = p.monoBassHz >= 20.0f ? p.monoBassHz : 0.0;
        glueAmt.tgt = prof.glue;
        glueAtk.tgt = prof.glueAttackMs;
        wantSat     = prof.sat;
        driveDb.tgt = (curSat == wantSat) ? prof.driveDb : 0.0;
        const int ms = matchState.load();
        gain.tgt    = (ms == Matching || ms == Finished) ? (double) matchGainDb.load() : std::clamp ((double) p.gainDb, -12.0, 24.0);
        ceiling.tgt = std::clamp ((double) p.ceilingDb, -6.0, 0.0);
        pendingProfDrive = prof.driveDb;
    }

    void snapSmoothers()
    {
        for (auto* a : { &profGain, &userFreq, &userQ, &userGain })
            for (auto& s : *a) s.cur = s.tgt;
        for (auto* s : { &width, &monoHz, &glueAmt, &driveDb, &gain, &ceiling, &glueAtk }) s->cur = s->tgt;
        curSat = wantSat; driveDb.cur = driveDb.tgt = pendingProfDrive;
        glueAtkCoef = 1.0 - std::exp (-1.0 / (std::max (1.0, glueAtk.cur) * 0.001 * sampleRate));
        bypassMix = p.bypass ? 1.0 : 0.0;
        gainLin = dbToGain (gain.cur); lastGainDb = gain.cur; lastCeilDb = ceiling.cur; ceilLin = dbToGain (ceiling.cur);
        redesignAll (true);
    }

    static bool moveToward (Smoothed& s, double coef, double eps)
    {
        if (s.cur == s.tgt) return false;
        s.cur += (s.tgt - s.cur) * coef;
        if (std::abs (s.tgt - s.cur) < eps) s.cur = s.tgt;
        return true;
    }

    void stepSmoothers()
    {
        bool changed = false;
        for (int b = 0; b < kNumBands; ++b)
        {
            bool c = false;
            c |= moveToward (profGain[b], blockCoef, 1e-4);
            if (c) profDirty[b] = true;
            bool u = false;
            u |= moveToward (userFreq[b], blockCoef, 1e-3);
            u |= moveToward (userQ[b], blockCoef, 1e-5);
            u |= moveToward (userGain[b], blockCoef, 1e-4);
            if (u) userDirty[b] = true;
            changed |= c | u;
        }
        if (changed) redesignAll (false);
        if (moveToward (monoHz, blockCoef, 0.01) || monoDirty) { designMono(); monoDirty = false; }
        moveToward (glueAmt, blockCoef, 1e-5);
        moveToward (glueAtk, blockCoef, 1e-3);
        glueAtkCoef = 1.0 - std::exp (-1.0 / (std::max (1.0, glueAtk.cur) * 0.001 * sampleRate));
        // saturation type switches only while its drive is faded to zero
        if (curSat != wantSat)
        {
            driveDb.tgt = 0.0;
            if (driveDb.cur < 0.01) { curSat = wantSat; driveDb.cur = 0.0; driveDb.tgt = pendingProfDrive; }
        }
        moveToward (driveDb, blockCoef * 2, 1e-4);
        moveToward (ceiling, blockCoef, 1e-5);
    }

    void redesignAll (bool force)
    {
        for (int b = 0; b < kNumBands; ++b)
        {
            const auto& s = bandSpecs()[b];
            if (force || profDirty[b])
            {
                const auto c = design (s.type, sampleRate, s.defFreq, kProfileQ, profGain[b].cur);
                profileEq[0][b].c = c; profileEq[1][b].c = c;
                profActive[b] = std::abs (profGain[b].cur) > 1e-5;
                profDirty[b] = false;
            }
            if (force || userDirty[b])
            {
                const auto c = design (s.type, sampleRate, userFreq[b].cur, userQ[b].cur, userGain[b].cur);
                userEq[0][b].c = c; userEq[1][b].c = c;
                userActive[b] = std::abs (userGain[b].cur) > 1e-5;
                userDirty[b] = false;
            }
        }
        if (force) designMono();
    }

    void designMono()
    {
        monoOn = monoHz.cur >= 19.5;
        const auto c = designHighPass (sampleRate, std::max (20.0, monoHz.cur));
        for (auto& b : monoHp) b.c = c;
    }

    // ---------------- per-sample chain
    inline void processSample (double& l, double& r)
    {
        // 1-2. tone
        for (int b = 0; b < kNumBands; ++b)
            if (profActive[b]) { l = profileEq[0][b].process (l); r = profileEq[1][b].process (r); }
            else { profileEq[0][b].reset(); profileEq[1][b].reset(); }
        for (int b = 0; b < kNumBands; ++b)
            if (userActive[b]) { l = userEq[0][b].process (l); r = userEq[1][b].process (r); }
            else { userEq[0][b].reset(); userEq[1][b].reset(); }

        // 3. glue compressor (RMS detector, linked, soft knee)
        if (glueAmt.cur > 1e-4 || glueGain < 0.99999)
        {
            const double x2 = std::max (l * l, r * r);
            glueEnv += (x2 - glueEnv) * (x2 > glueEnv ? glueAtkCoef : glueRelCoef);
            if (x2 > 1e-10) glueLong += (x2 - glueLong) * glueLongCoef; // program-adaptive threshold
            const double lev = 10.0 * std::log10 (glueEnv + 1e-20);
            const double thr = std::clamp (10.0 * std::log10 (glueLong + 1e-20) + kGlueAboveAvgDb, -40.0, -3.0);
            const double ratio = 1.0 + glueAmt.cur; // up to 2:1
            const double over = lev - thr;
            double grDb = 0;
            if (over > kGlueKneeDb / 2) grDb = over * (1.0 - 1.0 / ratio);
            else if (over > -kGlueKneeDb / 2)
            {
                const double t = over + kGlueKneeDb / 2;
                grDb = (1.0 - 1.0 / ratio) * t * t / (2.0 * kGlueKneeDb);
            }
            grDb = std::min (grDb, kGlueMaxGrDb);
            const double tgt = dbToGain (-grDb);
            glueGain += (tgt - glueGain) * smoothCoef;
            if (glueAmt.cur <= 1e-4 && std::abs (1.0 - glueGain) < 1e-6) glueGain = 1.0;
            l *= glueGain; r *= glueGain;
            glueGrMax = std::max (glueGrMax, -gainToDb (glueGain));
        }

        // 4. era saturation (level compensated, so small signals pass at unity)
        if (driveDb.cur > 1e-4)
        {
            const double k = 0.35 * dbToGain (driveDb.cur);
            l = saturate (l * k, 0) / k;
            r = saturate (r * k, 1) / k;
        }

        // 5. stereo spread (M/S) with mono bass
        width.cur += (width.tgt - width.cur) * smoothCoef;
        if (std::abs (width.tgt - width.cur) < 1e-7) width.cur = width.tgt;
        if (width.cur != 1.0 || monoOn)
        {
            const double m = 0.5 * (l + r);
            double s = 0.5 * (l - r) * width.cur;
            if (monoOn) s = monoHp[0].process (monoHp[1].process (s));
            else { monoHp[0].reset(); monoHp[1].reset(); }
            l = m + s; r = m - s;
        }

        // 6. loudness gain
        gain.cur += (gain.tgt - gain.cur) * smoothCoef;
        if (std::abs (gain.tgt - gain.cur) < 1e-6) gain.cur = gain.tgt;
        if (gain.cur != lastGainDb) { gainLin = dbToGain (gain.cur); lastGainDb = gain.cur; }
        l *= gainLin; r *= gainLin;

        // 7. true-peak lookahead limiter
        if (ceiling.cur != lastCeilDb) { ceilLin = dbToGain (ceiling.cur); lastCeilDb = ceiling.cur; }
        const double pk = std::max (tp[0].push (l), tp[1].push (r)) * tpSafety;
        const double g = pk > ceilLin ? ceilLin / pk : 1.0;
        // sliding minimum over holdLen samples (monotonic queue)
        pushMin (g);
        const double held = holdVal[(size_t) qHead];
        // release (instant attack, the moving average below provides the ramp)
        if (held < relEnv) relEnv = held;
        else relEnv += (held - relEnv) * relCoef;
        // moving average over the lookahead
        avgSum += relEnv - avgBuf[(size_t) avgPos];
        avgBuf[(size_t) avgPos] = relEnv;
        avgPos = (avgPos + 1) % lookahead;
        if (avgPos == 0) { double s = 0; for (double v : avgBuf) s += v; avgSum = s; }
        double lg = std::min (1.0, avgSum / lookahead);
        if (lg > 0.999999999) lg = 1.0;
        // delay the audio
        const size_t dp = (size_t) delayPos;
        const size_t rp = (size_t) ((delayPos + 1) % delayLen); // oldest = latencySamples ago
        delay[0][dp] = l; delay[1][dp] = r;
        l = delay[0][rp] * lg;
        r = delay[1][rp] * lg;
        // safety: never let a sample past the ceiling
        if (lg < 1.0 || std::abs (l) > ceilLin || std::abs (r) > ceilLin)
        {
            l = std::clamp (l, -ceilLin, ceilLin);
            r = std::clamp (r, -ceilLin, ceilLin);
        }
        grMax = std::max (grMax, -gainToDb (lg));
    }

    inline void pushMin (double g)
    {
        const int cap = (int) holdVal.size();
        // drop larger values from the back
        while (qHead != qTail)
        {
            const int last = (qTail - 1 + cap) % cap;
            if (holdVal[(size_t) last] >= g) qTail = last; else break;
        }
        holdVal[(size_t) qTail] = g; holdIdx[(size_t) qTail] = sampleIndex;
        qTail = (qTail + 1) % cap;
        // expire the front
        while (holdIdx[(size_t) qHead] <= sampleIndex - holdLen) qHead = (qHead + 1) % cap;
        ++sampleIndex;
    }

    inline double saturate (double u, int ch)
    {
        switch (curSat)
        {
            case SatType::Tube:   // asymmetric: mostly 2nd harmonic, DC removed afterwards
            {
                const double y = std::tanh (u + 0.25 * u * u) - std::tanh (0.0);
                return dcBlock[ch].process (y);
            }
            case SatType::Tape:   // symmetric: mostly 3rd harmonic, soft
                return std::tanh (u);
            case SatType::Console: // firmer knee
            {
                const double x = std::clamp (u, -1.5, 1.5);
                return x - (4.0 / 27.0) * x * x * x;
            }
            case SatType::Clean:
            default:              // very gentle
                return u / std::sqrt (1.0 + 0.25 * u * u);
        }
    }

    // ---------------- meters
    inline void meterSample (double l, double r)
    {
        const double m = 0.5 * (l + r), s = 0.5 * (l - r);
        cLR += (l * r - cLR) * corrCoef;
        cLL += (l * l - cLL) * corrCoef;
        cRR += (r * r - cRR) * corrCoef;
        cMM += (m * m - cMM) * corrCoef;
        cSS += (s * s - cSS) * corrCoef;
        pkL = std::max (std::abs (l), pkL * peakDecay);
        pkR = std::max (std::abs (r), pkR * peakDecay);
        const double t = std::max (tpOut[0].push (l), tpOut[1].push (r));
        tpNow = std::max (tpNow, t);
        tpHold = std::max (tpHold, t);

        const int w = scopeWrite.load (std::memory_order_relaxed);
        scopeL[(size_t) w].store ((float) l, std::memory_order_relaxed);
        scopeR[(size_t) w].store ((float) r, std::memory_order_relaxed);
        scopeWrite.store ((w + 1) % kScopeSize, std::memory_order_release);

        if (loud.push (l, r)) onLoudnessStep();
    }

    void beginMatch()
    {
        matchSeconds = 0; matchPeakMomentary = -100; grMaxRecent = 0;
    }

    void onLoudnessStep()
    {
        if (matchState.load() != Matching) return;
        const double mom = loud.momentaryLufs();
        if (mom < -45.0) return; // silence: wait
        matchPeakMomentary = std::max (matchPeakMomentary - 0.05, mom);
        if (mom < matchPeakMomentary - 8.0) return; // ignore quiet passages
        matchSeconds += 0.1;
        // closed loop: fast first, finer later
        const double rate = matchSeconds < 4.0 ? 0.1 : 0.025;
        double err = p.targetLufs - mom;
        // the limiter can't make it louder than this: don't wind up
        if (err > 0 && grMaxRecent > 8.0) err = 0;
        const double g = std::clamp ((double) matchGainDb.load() + rate * err, -12.0, 24.0);
        matchGainDb.store ((float) g);
        matchProgress.store ((float) std::min (1.0, matchSeconds / kMatchMaxSeconds));
        if (matchSeconds >= kMatchMaxSeconds) stopMatch();
    }

    void publishMeters()
    {
        meters.momentary.store ((float) loud.momentaryLufs());
        meters.shortTerm.store ((float) loud.shortTermLufs());
        meters.integrated.store ((float) loud.integratedLufs());
        meters.truePeakDb.store ((float) gainToDb (tpNow));
        meters.truePeakMaxDb.store ((float) gainToDb (tpHold));
        tpNow = 0;
        meters.grDb.store ((float) grMax);
        grMaxRecent = std::max (grMax, grMaxRecent * 0.9);
        grMax = 0;
        meters.glueGrDb.store ((float) glueGrMax); glueGrMax = 0;
        const bool sil = (cLL + cRR) < 1e-9;
        meters.silent.store (sil);
        meters.correlation.store (sil ? 1.0f : (float) std::clamp (cLR / std::sqrt (cLL * cRR + 1e-30), -1.0, 1.0));
        meters.sideMidDb.store (sil ? -100.0f : (float) (10.0 * std::log10 ((cSS + 1e-20) / (cMM + 1e-20))));
        meters.peakL.store ((float) gainToDb (pkL));
        meters.peakR.store ((float) gainToDb (pkR));
        meters.spreadDb.store ((float) gainToDb (width.cur));
    }

    // ---------------- state
    Params p;
    double sampleRate = 48000;
    int lookahead = 72, holdLen = 74, latencySamples = 78, delayLen = 79;

    std::array<std::array<Biquad, kNumBands>, 2> profileEq {}, userEq {};
    std::array<bool, kNumBands> profActive {}, userActive {}, profDirty {}, userDirty {};
    std::array<Biquad, 2> monoHp {};
    std::array<Biquad, 2> dcBlock { { { designHighPass (48000, 5.0), 0, 0 }, { designHighPass (48000, 5.0), 0, 0 } } };
    bool monoOn = false, monoDirty = true;

    double glueEnv = 0, glueGain = 1, glueGrMax = 0, glueAtkCoef = 0.001, glueRelCoef = 0.0001, glueLong = 1e-3, glueLongCoef = 1e-5;
    double gainLin = 1, lastGainDb = 0, ceilLin = 0.891, lastCeilDb = -1;
    double pendingProfDrive = 0;

    std::array<TruePeakDetector, 2> tp {}, tpOut {};
    std::array<std::vector<double>, 2> delay, dryDelay;
    int delayPos = 0;
    std::vector<double> avgBuf, holdVal;
    std::vector<long long> holdIdx;
    double avgSum = 0; int avgPos = 0;
    int qHead = 0, qTail = 0; long long sampleIndex = 0;
    double relEnv = 1, relCoef = 0.001, corrCoef = 0.0001, smoothCoef = 0.001, blockCoef = 0.05, peakDecay = 0.999;
    double grMax = 0, grMaxRecent = 0, tpSafety = 1.0116;
    double cLR = 0, cLL = 0, cRR = 0, cMM = 0, cSS = 0, pkL = 0, pkR = 0, tpNow = 0, tpHold = 0;
    double bypassMix = 0;
    bool firstBlock = true;

    LoudnessMeter loud;
    std::atomic<bool> resetIntegratedRequest { false }, matchStartRequest { false };
    std::atomic<int> matchState { Idle };
    std::atomic<float> matchGainDb { 0 }, matchProgress { 0 };
    double matchSeconds = 0, matchPeakMomentary = -100;

};

} // namespace keystone

#if defined(__GNUC__)
 #pragma GCC diagnostic pop
#endif
