// Renders the Keystone faceplate in each finish to PNG (used for docs/images).
// Build with -DKEYSTONE_SNAPSHOT=ON, then: ./keystone_snapshot docs/images
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <random>

static void setP (KeystoneProcessor& p, const juce::String& id, float v)
{
    if (auto* prm = p.apvts.getParameter (id)) prm->setValueNotifyingHost (prm->convertTo0to1 (v));
}

// A few seconds of simple "music": kick, snare, hats, bass and a wide pad.
static void renderMusic (juce::AudioBuffer<float>& buf, double fs)
{
    std::mt19937 rng (3);
    std::uniform_real_distribution<float> u (-1.0f, 1.0f);
    const int n = buf.getNumSamples();
    auto* L = buf.getWritePointer (0); auto* R = buf.getWritePointer (1);
    const double beat = 0.5;
    double bassPh = 0, hp = 0;
    const double chords[2][3] = { { 220.0, 277.18, 329.63 }, { 196.0, 246.94, 293.66 } };
    for (int i = 0; i < n; ++i)
    {
        const double t = i / fs, tb = std::fmod (t, beat), bar = std::fmod (t, 4 * beat);
        double l = 0, r = 0;
        // kick
        const double kf = 50.0 + 90.0 * std::exp (-tb * 40.0);
        const double kick = std::sin (2 * juce::MathConstants<double>::pi * kf * tb) * std::exp (-tb * 9.0) * 0.55;
        l += kick; r += kick;
        // snare on 2 and 4
        const double ts = std::fmod (t + beat, 2 * beat);
        if (ts < 0.2) { const double sn = u (rng) * std::exp (-ts * 22.0) * 0.22; l += sn; r += sn * 0.9; }
        // hats (off-beats, slightly right)
        const double th = std::fmod (t + beat * 0.5, beat);
        if (th < 0.05) { hp = 0.6 * hp + u (rng); const double h = (u (rng) - 0.6 * hp * 0.1) * std::exp (-th * 90.0) * 0.07; l += h * 0.6; r += h; }
        // bass
        const double bf = bar < 2 * beat ? 55.0 : 49.0;
        bassPh += bf / fs; bassPh -= std::floor (bassPh);
        const double bass = (2.0 * bassPh - 1.0) * 0.12 * (0.6 + 0.4 * std::exp (-tb * 6.0));
        l += bass; r += bass;
        // pad: slightly detuned left/right for width
        const auto& ch = chords[(int) std::fmod (t / (4 * beat), 2.0)];
        for (int k = 0; k < 3; ++k)
        {
            l += 0.045 * std::sin (2 * juce::MathConstants<double>::pi * ch[k] * 1.0000 * t);
            r += 0.045 * std::sin (2 * juce::MathConstants<double>::pi * ch[k] * 1.0035 * t + 0.6 * k);
        }
        L[i] = (float) l; R[i] = (float) r;
    }
}

int main (int argc, char** argv)
{
    const juce::File outDir (argc > 1 ? juce::File::getCurrentWorkingDirectory().getChildFile (argv[1])
                                      : juce::File::getCurrentWorkingDirectory());
    outDir.createDirectory();
    juce::ScopedJuceInitialiser_GUI gui;

    const double fs = 48000; const int block = 512;
    KeystoneProcessor proc;
    proc.setPlayConfigDetails (2, 2, fs, block);
    proc.prepareToPlay (fs, block);

    setP (proc, ids::era, 0); setP (proc, ids::genre, 3); setP (proc, ids::style, 2);
    setP (proc, ids::amount, 100);
    const float gains[] = { 1.5f, -1.5f, 0.0f, 0.8f, 2.0f, 0.0f, 2.5f };
    for (int b = 0; b < keystone::kNumBands; ++b) setP (proc, ids::bandGain (b), gains[b]);
    setP (proc, ids::bandFreq (1), 320.0f); setP (proc, ids::bandQ (4), 1.4f);
    setP (proc, ids::width, 115); setP (proc, ids::monoBass, 100);
    setP (proc, ids::target, -9.0f); setP (proc, ids::ceiling, -1.0f);
    setP (proc, ids::gain, 7.5f);

    juce::AudioBuffer<float> music (2, (int) (fs * 12));
    renderMusic (music, fs);
    juce::MidiBuffer midi;
    juce::AudioBuffer<float> b (2, block);
    auto play = [&] (double seconds) {
        const int total = (int) (fs * seconds);
        for (int done = 0; done + block <= total; done += block)
        {
            const int pos = done % (music.getNumSamples() - block);
            b.copyFrom (0, 0, music, 0, pos, block); b.copyFrom (1, 0, music, 1, pos, block);
            proc.processBlock (b, midi);
        }
    };
    // MATCH for 12 s, as a user would, then play on so the meters settle
    proc.startMatch();
    play (12.0);
    proc.stopMatch();
    proc.resetIntegrated();
    play (8.0);
    std::printf ("matched gain %.1f dB, integrated %.1f LUFS\n", proc.apvts.getRawParameterValue (ids::gain)->load(),
                 proc.core.meters.integrated.load());

    std::unique_ptr<juce::AudioProcessorEditor> ed (proc.createEditor());
    auto* ke = dynamic_cast<KeystoneEditor*> (ed.get());
    ed->setSize (ui::kBaseW, ui::kBaseH);
    const char* names[] = { "silver", "gunmetal-blue", "burnt-orange", "vintage",
                            "glacier-blue", "pecan", "enamel-cream", "enamel-black" };
    for (int f = 0; f < kNumFinishes; ++f)
    {
        proc.setFinish ((Finish) f, false);
        ke->refreshNow();
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, argc > 2 ? juce::String (argv[2]).getFloatValue() : 1.0f);
        juce::File file = outDir.getChildFile (juce::String (names[f]) + ".png");
        file.deleteFile();
        juce::FileOutputStream os (file);
        juce::PNGImageFormat png;
        png.writeImageToStream (img, os);
        std::printf ("wrote %s\n", file.getFullPathName().toRawUTF8());

        // the plate colour must match the finish's swatch colour
        const auto& metal = ui::brushedMetal ((Finish) f);
        double rs = 0, gs = 0, bs = 0; int n = 0;
        for (int y = 1700; y < 1780; y += 3) for (int x = 1200; x < 2400; x += 5)
        { const auto c = metal.getPixelAt (x, y); rs += c.getRed(); gs += c.getGreen(); bs += c.getBlue(); ++n; }
        const auto base = ui::palette ((Finish) f).base;
        const double err = std::abs (rs / n - base.getRed()) + std::abs (gs / n - base.getGreen()) + std::abs (bs / n - base.getBlue());
        std::printf ("  %-14s plate %3.0f %3.0f %3.0f  swatch %3d %3d %3d  %s\n", finishName ((Finish) f), rs / n, gs / n, bs / n,
                     base.getRed(), base.getGreen(), base.getBlue(), err < 45 ? "match" : "MISMATCH");
        if (err >= 45) return 1;
    }
    // the built-in instructions
    proc.setFinish (Finish::Silver, false);
    ke->faceplate().showInstructions (true);
    ke->refreshNow();
    {
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
        juce::File file = outDir.getChildFile ("instructions.png");
        file.deleteFile();
        juce::FileOutputStream os (file);
        juce::PNGImageFormat().writeImageToStream (img, os);
        std::printf ("wrote %s\n", file.getFullPathName().toRawUTF8());
    }
    return 0;
}
