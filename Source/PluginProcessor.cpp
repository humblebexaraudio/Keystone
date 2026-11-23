#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace keystone;

// ---------------------------------------------------------------- parameter text
static juce::String hzText (float v, int)
{
    return v >= 1000.0f ? juce::String (v / 1000.0f, v >= 10000.0f ? 1 : 2) + " kHz"
                        : juce::String (juce::roundToInt (v)) + " Hz";
}
static float hzValue (const juce::String& t)
{
    const auto s = t.trim().toLowerCase();
    const float v = s.getFloatValue();
    return s.contains ("k") ? v * 1000.0f : v;
}
static juce::String dbText (float v, int)   { return (v > 0.04f ? "+" : "") + juce::String (v, 1) + " dB"; }
static juce::String lufsText (float v, int) { return juce::String (v, 1) + " LUFS"; }
static juce::String tpText (float v, int)   { return juce::String (v, 1) + " dBTP"; }
static juce::String pctText (float v, int)  { return juce::String (juce::roundToInt (v)) + " %"; }
static juce::String qText (float v, int)    { return juce::String (v, 2); }
static juce::String monoText (float v, int) { return v < 20.0f ? juce::String ("OFF") : juce::String (juce::roundToInt (v)) + " Hz"; }

static juce::NormalisableRange<float> freqRange (float lo, float hi)
{
    juce::NormalisableRange<float> r (lo, hi);
    r.setSkewForCentre (std::sqrt (lo * hi));
    return r;
}

juce::AudioProcessorValueTreeState::ParameterLayout KeystoneProcessor::createLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout layout;
    auto attr = [] (auto toText, auto fromText) {
        return AudioParameterFloatAttributes().withStringFromValueFunction (toText).withValueFromStringFunction (fromText);
    };
    auto num = [] (const String& t) { return t.getFloatValue(); };

    StringArray eras, genres, styles;
    for (int i = 0; i < kNumEras; ++i)   eras.add (eraName (i));
    for (int i = 0; i < kNumGenres; ++i) genres.add (genreName (i));
    for (int i = 0; i < kNumStyles; ++i) styles.add (styleName (i));

    auto profile = std::make_unique<AudioProcessorParameterGroup> ("profile", "Profile", "|");
    profile->addChild (std::make_unique<AudioParameterChoice> (ParameterID { ids::era, 1 }, "Era", eras, 0));
    profile->addChild (std::make_unique<AudioParameterChoice> (ParameterID { ids::genre, 1 }, "Genre", genres, 3));
    profile->addChild (std::make_unique<AudioParameterChoice> (ParameterID { ids::style, 1 }, "Style", styles, 0));
    profile->addChild (std::make_unique<AudioParameterFloat> (ParameterID { ids::amount, 1 }, "Profile Amount",
                                                              NormalisableRange<float> (0.0f, 150.0f, 1.0f), 100.0f,
                                                              attr (pctText, num)));
    layout.add (std::move (profile));

    auto eq = std::make_unique<AudioProcessorParameterGroup> ("eq", "EQ", "|");
    eq->addChild (std::make_unique<AudioParameterBool> (ParameterID { ids::eqOn, 1 }, "EQ On", true));
    for (int b = 0; b < kNumBands; ++b)
    {
        const auto& s = bandSpecs()[(size_t) b];
        const String n (s.name);
        eq->addChild (std::make_unique<AudioParameterFloat> (ParameterID { ids::bandFreq (b), 1 }, n + " Freq",
                                                             freqRange (s.minFreq, s.maxFreq), s.defFreq, attr (hzText, hzValue)));
        NormalisableRange<float> qr (kMinQ, kMaxQ); qr.setSkewForCentre (0.9f);
        eq->addChild (std::make_unique<AudioParameterFloat> (ParameterID { ids::bandQ (b), 1 }, n + " Q",
                                                             qr, s.defQ, attr (qText, num)));
        eq->addChild (std::make_unique<AudioParameterFloat> (ParameterID { ids::bandGain (b), 1 }, n + " Gain",
                                                             NormalisableRange<float> (-kMaxBandGainDb, kMaxBandGainDb, 0.1f), 0.0f,
                                                             attr (dbText, num)));
    }
    layout.add (std::move (eq));

    auto st = std::make_unique<AudioProcessorParameterGroup> ("stereo", "Stereo Spread", "|");
    st->addChild (std::make_unique<AudioParameterFloat> (ParameterID { ids::width, 1 }, "Stereo Spread",
                                                         NormalisableRange<float> (0.0f, 200.0f, 1.0f), 100.0f, attr (pctText, num)));
    NormalisableRange<float> mr (0.0f, 300.0f, 1.0f);
    st->addChild (std::make_unique<AudioParameterFloat> (ParameterID { ids::monoBass, 1 }, "Mono Bass", mr, 0.0f,
                                                         attr (monoText, [] (const String& t) { return t.trim().equalsIgnoreCase ("off") ? 0.0f : t.getFloatValue(); })));
    layout.add (std::move (st));

    auto ld = std::make_unique<AudioProcessorParameterGroup> ("loudness", "Loudness", "|");
    ld->addChild (std::make_unique<AudioParameterFloat> (ParameterID { ids::target, 1 }, "Target Loudness",
                                                         NormalisableRange<float> (-24.0f, -6.0f, 0.1f), -9.0f, attr (lufsText, num)));
    ld->addChild (std::make_unique<AudioParameterFloat> (ParameterID { ids::gain, 1 }, "Loudness Gain",
                                                         NormalisableRange<float> (-12.0f, 24.0f, 0.1f), 0.0f, attr (dbText, num)));
    ld->addChild (std::make_unique<AudioParameterFloat> (ParameterID { ids::ceiling, 1 }, "Ceiling",
                                                         NormalisableRange<float> (-6.0f, 0.0f, 0.1f), -1.0f, attr (tpText, num)));
    layout.add (std::move (ld));

    layout.add (std::make_unique<AudioParameterBool> (ParameterID { ids::bypass, 1 }, "Bypass", false));
    return layout;
}

// ---------------------------------------------------------------- lifecycle
KeystoneProcessor::KeystoneProcessor()
    : AudioProcessor (BusesProperties()
                        .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "KEYSTONE", createLayout())
{
    auto raw = [this] (const juce::String& id) { return apvts.getRawParameterValue (id); };
    pEra = raw (ids::era); pGenre = raw (ids::genre); pStyle = raw (ids::style); pAmount = raw (ids::amount);
    pEqOn = raw (ids::eqOn); pWidth = raw (ids::width); pMono = raw (ids::monoBass);
    pTarget = raw (ids::target); pGainDb = raw (ids::gain); pCeiling = raw (ids::ceiling); pBypass = raw (ids::bypass);
    for (int b = 0; b < kNumBands; ++b)
    {
        pFreq[(size_t) b] = raw (ids::bandFreq (b));
        pQ[(size_t) b]    = raw (ids::bandQ (b));
        pGain[(size_t) b] = raw (ids::bandGain (b));
    }

    // the default finish for new instances is the last one picked
    juce::PropertiesFile settings (settingsOptions());
    apvts.state.setProperty ("finish", settings.getIntValue ("defaultFinish", (int) Finish::Silver), nullptr);

    startTimerHz (20);
}

KeystoneProcessor::~KeystoneProcessor() { stopTimer(); }

juce::PropertiesFile::Options KeystoneProcessor::settingsOptions()
{
    juce::PropertiesFile::Options o;
    o.applicationName = "Keystone";
    o.folderName = "Humble Bexar Audio";
    o.filenameSuffix = ".settings";
    o.osxLibrarySubFolder = "Application Support";
    return o;
}

void KeystoneProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    core.prepare (sampleRate, samplesPerBlock);
    core.setParams (currentParams());
    core.reset();
    setLatencySamples (core.latency());
    monoScratch.setSize (1, juce::jmax (1, samplesPerBlock));
}

bool KeystoneProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo()) return false;
    return layouts.getMainInputChannelSet() == out;
}

keystone::Params KeystoneProcessor::currentParams() const
{
    Params p;
    p.era = juce::roundToInt (pEra->load());
    p.genre = juce::roundToInt (pGenre->load());
    p.style = juce::roundToInt (pStyle->load());
    p.amount = pAmount->load() / 100.0f;
    p.eqOn = pEqOn->load() > 0.5f;
    for (int b = 0; b < kNumBands; ++b)
    {
        p.bands[(size_t) b].freq = pFreq[(size_t) b]->load();
        p.bands[(size_t) b].q = pQ[(size_t) b]->load();
        p.bands[(size_t) b].gainDb = pGain[(size_t) b]->load();
    }
    p.widthPct = pWidth->load();
    p.monoBassHz = pMono->load();
    p.targetLufs = pTarget->load();
    p.gainDb = pGainDb->load();
    p.ceilingDb = pCeiling->load();
    p.bypass = pBypass->load() > 0.5f;
    return p;
}

void KeystoneProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    runCore (buffer, false);
}

void KeystoneProcessor::processBlockBypassed (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    runCore (buffer, true); // keeps the latency identical when the host bypasses us
}

void KeystoneProcessor::runCore (juce::AudioBuffer<float>& buffer, bool forceBypass)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    const int numIn = getTotalNumInputChannels();
    for (int ch = numIn; ch < getTotalNumOutputChannels(); ++ch) buffer.clear (ch, 0, n);
    if (n == 0 || buffer.getNumChannels() == 0) return;

    auto p = currentParams();
    if (forceBypass) p.bypass = true;
    core.setParams (p);

    if (buffer.getNumChannels() >= 2)
    {
        core.process (buffer.getWritePointer (0), buffer.getWritePointer (1), n);
    }
    else
    {
        if (monoScratch.getNumSamples() < n) monoScratch.setSize (1, n, false, false, true);
        auto* l = buffer.getWritePointer (0);
        auto* r = monoScratch.getWritePointer (0);
        std::copy (l, l + n, r);
        core.process (l, r, n);
        for (int i = 0; i < n; ++i) l[i] = 0.5f * (l[i] + r[i]);
    }
}

// ---------------------------------------------------------------- match
void KeystoneProcessor::startMatch()
{
    core.startMatch (pGainDb->load());
    if (auto* prm = apvts.getParameter (ids::gain); prm != nullptr && ! matchGestureOpen)
    {
        prm->beginChangeGesture();
        matchGestureOpen = true;
    }
}

void KeystoneProcessor::stopMatch() { core.stopMatch(); timerCallback(); }

void KeystoneProcessor::timerCallback()
{
    const int st = core.getMatchState();
    if (st == MasteringCore::Idle) return;
    setParam (ids::gain, core.getMatchGainDb());
    if (st == MasteringCore::Finished)
    {
        core.acknowledgeMatch();
        if (matchGestureOpen)
            if (auto* prm = apvts.getParameter (ids::gain)) prm->endChangeGesture();
        matchGestureOpen = false;
    }
}

void KeystoneProcessor::setParam (const juce::String& id, float value)
{
    if (auto* prm = apvts.getParameter (id))
    {
        const float norm = prm->convertTo0to1 (value);
        if (std::abs (prm->getValue() - norm) > 1.0e-6f) prm->setValueNotifyingHost (norm);
    }
}

void KeystoneProcessor::applyProfileSuggestions()
{
    const auto p = currentParams();
    const auto prof = makeProfile (p.era, p.genre, p.style, 1.0f);
    for (auto& [id, v] : { std::pair<juce::String, float> { ids::target, prof.suggestedLufs },
                           std::pair<juce::String, float> { ids::monoBass, prof.monoBassHz } })
        if (auto* prm = apvts.getParameter (id))
        {
            prm->beginChangeGesture();
            setParam (id, v);
            prm->endChangeGesture();
        }
}

// ---------------------------------------------------------------- finish
Finish KeystoneProcessor::getFinish() const
{
    return (Finish) juce::jlimit (0, kNumFinishes - 1, (int) apvts.state.getProperty ("finish", 0));
}

void KeystoneProcessor::setFinish (Finish f, bool makeDefault)
{
    apvts.state.setProperty ("finish", (int) f, nullptr);
    if (makeDefault)
    {
        juce::PropertiesFile settings (settingsOptions());
        settings.setValue ("defaultFinish", (int) f);
        settings.saveIfNeeded();
    }
}

// ---------------------------------------------------------------- state
void KeystoneProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    if (auto xml = state.createXml()) copyXmlToBinary (*xml, destData);
}

void KeystoneProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
        {
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
        }
}

juce::AudioProcessorEditor* KeystoneProcessor::createEditor() { return new KeystoneEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new KeystoneProcessor(); }
