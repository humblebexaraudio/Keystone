#include "PluginEditor.h"
#include "BexarLogo.h"

#if defined(__GNUC__)
 #pragma GCC diagnostic ignored "-Wfloat-equal" // change detection compares exact parameter values
#endif

using namespace keystone;
using juce::Colour;
using juce::Rectangle;

// ================================================================ layout (base 1400 x 900)
namespace geo
{
    const Rectangle<int> profile   { 30, 88, 1340, 150 };
    const Rectangle<int> eq        { 30, 252, 880, 372 };
    const Rectangle<int> stereo    { 924, 252, 446, 372 };
    const Rectangle<int> loudness  { 30, 638, 1340, 196 };

    const Rectangle<int> logo      { 40, 20, 300, 60 };
    const Rectangle<int> help      { 1226, 52, 126, 24 };
    constexpr int eraX = 52, genreX = 266, styleX = 668, choiceY = 124, choiceDX = 94, choiceDY = 42;
    const Rectangle<int> amount    { 1060, 116, 88, 100 };
    const Rectangle<int> profScr   { 1166, 106, 186, 118 };

    const Rectangle<int> eqOn      { 808, 262, 86, 24 };
    const Rectangle<int> eqScr     { 48, 294, 844, 122 };
    inline int bandX (int b) { return 110 + b * 120; }

    const Rectangle<int> scope     { 942, 294, 220, 220 };
    const Rectangle<int> width     { 950, 536, 84, 84 };
    const Rectangle<int> mono      { 1070, 536, 84, 84 };
    const Rectangle<int> spread    { 1178, 294, 174, 54 };
    const Rectangle<int> sideMid   { 1178, 354, 174, 36 };
    const Rectangle<int> corr      { 1178, 398, 174, 40 };
    constexpr float ledX = 1192.0f, ledY0 = 454.0f, ledDY = 22.0f;
    const Rectangle<int> outL      { 1200, 536, 150, 14 };
    const Rectangle<int> outR      { 1200, 572, 150, 14 };

    const Rectangle<int> target    { 56, 672, 96, 112 };
    const Rectangle<int> gain      { 176, 672, 96, 112 };
    const Rectangle<int> ceiling   { 296, 672, 96, 112 };
    const Rectangle<int> match     { 412, 680, 120, 36 };
    const Rectangle<int> reset     { 412, 744, 120, 30 };
    const Rectangle<int> loudScr   { 552, 664, 540, 156 };
    const Rectangle<int> gr        { 1114, 690, 236, 16 };
    const Rectangle<int> glue      { 1114, 746, 236, 16 };

    const Rectangle<int> finishes  { 112, 852, 140, 24 };
    const Rectangle<int> bypass    { 1240, 850, 110, 30 };
    inline Rectangle<int> swatch (int i) { return { 104 + i * 26, 853, 20, 20 }; } // small circles
}

// ================================================================ palette, fonts, metal
namespace ui
{
const Palette& palette (Finish f)
{
    static const Palette p[kNumFinishes] = {
        // base          light          dark           letter         engrave        cap
        { Colour (0xffc6c9cd), Colour (0xffe8eaec), Colour (0xff9a9ea4), Colour (0xff141414), Colour (0xfff4f5f6), Colour (0xffd9dcdf), false }, // Silver
        { Colour (0xff3d4959), Colour (0xff58687e), Colour (0xff242c37), Colour (0xfff1f3f5), Colour (0xff141a22), Colour (0xff8a9bb0), false }, // Gunmetal Blue
        { Colour (0xffb4561f), Colour (0xffd47538), Colour (0xff7c3512), Colour (0xfffbf6f0), Colour (0xff4a1d08), Colour (0xffd8c7b8), false }, // Burnt Orange
        { Colour (0xffc0a36c), Colour (0xffdcc491), Colour (0xff86693c), Colour (0xff3a2410), Colour (0xffeedcb4), Colour (0xffd8c08a), true  }, // Vintage
        { Colour (0xff65abce), Colour (0xff9ccbe3), Colour (0xff3f7fa3), Colour (0xff141414), Colour (0xffd4ecf8), Colour (0xffefe6d2), false }, // Glacier Blue (#65ABCE, cream enamel caps)
        { Colour (0xff745f53), Colour (0xff97806f), Colour (0xff4d3e35), Colour (0xff141414), Colour (0xffb7a596), Colour (0xffd9dcdf), false }, // Pecan (#745F53, aluminium caps)
        { Colour (0xffece2cb), Colour (0xfff8f2e4), Colour (0xffcbbd9c), Colour (0xff2e2117), Colour (0xffffffff), Colour (0xffd9dadc), false, true }, // Polished Enamel Cream
        { Colour (0xff16171a), Colour (0xff45474e), Colour (0xff050506), Colour (0xfff2ede2), Colour (0xff000000), Colour (0xffcfd2d6), false, true }, // Polished Enamel Black
    };
    return p[juce::jlimit (0, kNumFinishes - 1, (int) f)];
}

juce::Font font (float height, bool bold, float kerning)
{
    auto o = juce::FontOptions (juce::Font::getDefaultSansSerifFontName(), height,
                                bold ? juce::Font::bold : juce::Font::plain);
    return juce::Font (o.withKerningFactor (kerning));
}

juce::Font monoFont (float height, bool bold)
{
    return juce::Font (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), height,
                                          bold ? juce::Font::bold : juce::Font::plain));
}

// Polished enamel: smooth glossy paint, no grain - a soft top-lit gradient, a clear-coat highlight
// band near the top, a broad diagonal reflection and a barely visible orange-peel texture.
static juce::Image makeEnamel (Finish f)
{
    const auto& pal = palette (f);
    const int W = kBaseW * 2, H = kBaseH * 2;
    juce::Image img (juce::Image::ARGB, W, H, false, juce::SoftwareImageType());
    juce::Random rng (777 + (int) f);
    juce::Image::BitmapData bd (img, juce::Image::BitmapData::writeOnly);
    const float br = pal.base.getFloatRed(), bgc = pal.base.getFloatGreen(), bb = pal.base.getFloatBlue();
    const float bright = pal.base.getPerceivedBrightness();
    const float specAmt = 0.05f + 0.20f * (1.0f - bright); // highlights read more on dark paint
    for (int y = 0; y < H; ++y)
    {
        const float fy = (float) y / H;
        const float band = std::exp (-std::pow ((fy - 0.075f) / 0.05f, 2.0f));      // clear-coat sheen
        for (int x = 0; x < W; ++x)
        {
            const float fx = (float) x / W;
            float lum = 1.0f + 0.06f * (0.5f - fy) + (rng.nextFloat() - 0.5f) * 0.006f;
            const float diag = std::exp (-std::pow ((fx - 0.9f * fy - 0.30f) * 4.0f, 2.0f)); // window reflection
            const float edge = std::min ({ fx, 1.0f - fx, fy * 1.55f, (1.0f - fy) * 1.55f });
            lum *= 1.0f - 0.10f * juce::jlimit (0.0f, 1.0f, 1.0f - edge / 0.03f);          // rounded edge falloff
            const float add = specAmt * (0.9f * band * (0.6f + 0.4f * fx) + 0.45f * diag);
            const float r = br * lum + add, g = bgc * lum + add, b = bb * lum + add * 1.02f;
            bd.setPixelColour (x, y, Colour ((juce::uint8) juce::jlimit (0, 255, (int) (r * 255.0f)),
                                             (juce::uint8) juce::jlimit (0, 255, (int) (g * 255.0f)),
                                             (juce::uint8) juce::jlimit (0, 255, (int) (b * 255.0f))));
        }
    }
    return img;
}

static juce::Image makeBrushedMetal (Finish f)
{
    const auto& pal = palette (f);
    if (pal.enamel) return makeEnamel (f);
    const int W = kBaseW * 2, H = kBaseH * 2;
    // A software ARGB image written through setPixelColour: the same pixel layout on every platform.
    // (On macOS/iOS a native RGB image is really stored as ARGB, so writing raw RGB bytes swaps red and blue.)
    juce::Image img (juce::Image::ARGB, W, H, false, juce::SoftwareImageType());
    juce::Random rng (1234 + (int) f * 77);
    juce::Image::BitmapData bd (img, juce::Image::BitmapData::writeOnly);

    // low-frequency blotches for the vintage patina
    struct Blob { float x, y, r, a; };
    std::vector<Blob> blobs;
    if (pal.worn)
        for (int i = 0; i < 60; ++i)
            blobs.push_back ({ rng.nextFloat() * W, rng.nextFloat() * H, 60.0f + rng.nextFloat() * 260.0f, 0.04f + rng.nextFloat() * 0.07f });

    std::vector<float> rowN ((size_t) H);
    float prev = 0;
    for (int y = 0; y < H; ++y) { prev = prev * 0.55f + (rng.nextFloat() - 0.5f) * 0.45f; rowN[(size_t) y] = prev; }

    const float br = pal.base.getFloatRed(), bgc = pal.base.getFloatGreen(), bb = pal.base.getFloatBlue();
    const juce::Colour patina (0xff5d6b45);
    for (int y = 0; y < H; ++y)
    {
        float streak = 0;
        const float fy = (float) y / H;
        for (int x = 0; x < W; ++x)
        {
            streak = streak * 0.985f + (rng.nextFloat() - 0.5f) * 0.12f;
            const float fx = (float) x / W;
            float lum = 1.0f + 0.05f * rowN[(size_t) y] + 0.38f * streak + (rng.nextFloat() - 0.5f) * 0.035f;
            lum += 0.07f * (0.5f - fy);                                            // top-lit
            lum += 0.05f * std::exp (-std::pow ((fx - fy * 0.6f - 0.25f) * 3.0f, 2.0f)); // soft diagonal sheen
            float r = br * lum, g = bgc * lum, b = bb * lum;
            if (pal.worn)
            {
                const float edge = std::min ({ fx, 1.0f - fx, fy * 1.55f, (1.0f - fy) * 1.55f });
                const float wear = juce::jlimit (0.0f, 1.0f, 1.0f - edge / 0.06f);
                const float d = 1.0f - 0.38f * wear * wear;
                r *= d; g *= d * 0.98f; b *= d * 0.94f;
                float pa = 0;
                for (const auto& bl : blobs)
                {
                    const float dx = x - bl.x, dy = y - bl.y, q = (dx * dx + dy * dy) / (bl.r * bl.r);
                    if (q < 1.0f) pa += bl.a * (1.0f - q);
                }
                pa = std::min (pa, 0.22f);
                r += (patina.getFloatRed() - r) * pa; g += (patina.getFloatGreen() - g) * pa; b += (patina.getFloatBlue() - b) * pa;
            }
            bd.setPixelColour (x, y, Colour ((juce::uint8) juce::jlimit (0, 255, (int) (r * 255.0f)),
                                             (juce::uint8) juce::jlimit (0, 255, (int) (g * 255.0f)),
                                             (juce::uint8) juce::jlimit (0, 255, (int) (b * 255.0f))));
        }
    }
    return img;
}

const juce::Image& brushedMetal (Finish f)
{
    static std::array<juce::Image, kNumFinishes> cache;
    auto& img = cache[(size_t) juce::jlimit (0, kNumFinishes - 1, (int) f)];
    if (! img.isValid()) img = makeBrushedMetal (f);
    return img;
}
} // namespace ui

static void drawGlass (juce::Graphics& g, Rectangle<float> r, float corner = 5.0f)
{
    // bezel
    g.setColour (juce::Colours::black.withAlpha (0.55f));
    g.fillRoundedRectangle (r.expanded (3.0f), corner + 2);
    g.setColour (Colour (0xff2a2a2a));
    g.drawRoundedRectangle (r.expanded (2.0f), corner + 1, 1.5f);
    juce::ColourGradient cg (Colour (0xff101411), r.getX(), r.getY(), Colour (0xff050605), r.getX(), r.getBottom(), false);
    g.setGradientFill (cg);
    g.fillRoundedRectangle (r, corner);
}

static void drawGlassReflection (juce::Graphics& g, Rectangle<float> r, float corner = 5.0f)
{
    juce::Path refl;
    refl.addRoundedRectangle (r.reduced (1.0f).withHeight (r.getHeight() * 0.42f), corner);
    juce::ColourGradient cg (juce::Colours::white.withAlpha (0.07f), r.getX(), r.getY(),
                             juce::Colours::white.withAlpha (0.0f), r.getX(), r.getY() + r.getHeight() * 0.42f, false);
    g.setGradientFill (cg);
    g.fillPath (refl);
}

static const Colour kPhosphor (0xff58f08a), kPhosphorDim (0xff2b7a48), kAmber (0xffffb347);

// ================================================================ look and feel
KeystoneLookAndFeel::KeystoneLookAndFeel()
{
    setColour (juce::Slider::textBoxTextColourId, kAmber);
    setColour (juce::Slider::textBoxBackgroundColourId, Colour (0xff121212));
    setColour (juce::Slider::textBoxOutlineColourId, Colour (0xff000000));
    setColour (juce::Slider::textBoxHighlightColourId, kAmber.withAlpha (0.35f));
    setColour (juce::TextEditor::textColourId, kAmber);
    setColour (juce::TextEditor::backgroundColourId, Colour (0xff121212));
    setColour (juce::TextEditor::highlightColourId, kAmber.withAlpha (0.35f));
    setColour (juce::CaretComponent::caretColourId, kAmber);
    setColour (juce::PopupMenu::backgroundColourId, Colour (0xff1c1c1c));
    setColour (juce::PopupMenu::textColourId, juce::Colours::white);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, Colour (0xff3a3a3a));
}

juce::Slider::SliderLayout KeystoneLookAndFeel::getSliderLayout (juce::Slider& s)
{
    juce::Slider::SliderLayout l;
    auto b = s.getLocalBounds();
    const int tbH = 16, tbW = juce::jmin (b.getWidth(), 78);
    l.textBoxBounds = Rectangle<int> (0, 0, tbW, tbH).withCentre ({ b.getCentreX(), b.getBottom() - tbH / 2 });
    l.sliderBounds = b.withTrimmedBottom (tbH + 2);
    return l;
}

juce::Label* KeystoneLookAndFeel::createSliderTextBox (juce::Slider& s)
{
    auto* l = LookAndFeel_V4::createSliderTextBox (s);
    l->setFont (ui::monoFont (11.0f));
    l->setJustificationType (juce::Justification::centred);
    l->setColour (juce::Label::textColourId, kAmber);
    l->setColour (juce::Label::backgroundColourId, Colour (0xff121212));
    l->setColour (juce::Label::outlineColourId, Colour (0xff000000));
    l->setColour (juce::Label::textWhenEditingColourId, kAmber);
    l->setColour (juce::Label::backgroundWhenEditingColourId, Colour (0xff121212));
    l->setColour (juce::Label::outlineWhenEditingColourId, kAmber);
    return l;
}

void KeystoneLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                                            float a0, float a1, juce::Slider& s)
{
    const auto& pal = ui::palette (finish);
    const bool small = dynamic_cast<Knob*> (&s) != nullptr && static_cast<Knob&> (s).isSmall();
    const float cx = x + w * 0.5f, cy = y + h * 0.5f;
    const float scaleR = juce::jmin (w, h) * 0.5f - 1.0f;
    const float R = scaleR - (small ? 5.0f : 8.0f); // skirt radius
    const float ang = a0 + pos * (a1 - a0);

    // printed scale
    const int ticks = small ? 11 : 21;
    for (int i = 0; i < ticks; ++i)
    {
        const float t = (float) i / (ticks - 1), a = a0 + t * (a1 - a0);
        const bool major = small || (i % 2 == 0);
        const float r0 = R + 2.5f, r1 = major ? scaleR : scaleR - 2.5f;
        const juce::Line<float> ln (cx + r0 * std::sin (a), cy - r0 * std::cos (a), cx + r1 * std::sin (a), cy - r1 * std::cos (a));
        g.setColour (pal.engrave.withAlpha (0.6f));
        g.drawLine ({ ln.getStart().translated (0, 0.8f), ln.getEnd().translated (0, 0.8f) }, major ? 1.4f : 1.0f);
        g.setColour (pal.letter.withAlpha (0.9f));
        g.drawLine (ln, major ? 1.4f : 1.0f);
    }

    // drop shadow
    {
        juce::Path sh; sh.addEllipse (cx - R, cy - R + 3.0f, 2 * R, 2 * R);
        juce::DropShadow (juce::Colours::black.withAlpha (0.55f), (int) (R * 0.35f), { 0, 3 }).drawForPath (g, sh);
    }

    // black knurled skirt
    {
        juce::ColourGradient sk (Colour (0xff3a3a3a), cx, cy - R, Colour (0xff050505), cx, cy + R, false);
        g.setGradientFill (sk);
        g.fillEllipse (cx - R, cy - R, 2 * R, 2 * R);
        const int knurls = small ? 28 : 44;
        for (int i = 0; i < knurls; ++i)
        {
            const float a = ang + juce::MathConstants<float>::twoPi * i / knurls;
            const float ri = R * 0.84f, ro = R - 0.6f;
            const float lightness = 0.5f + 0.5f * std::cos (a + 0.6f); // lit from top-left
            g.setColour (Colour (0xff000000).interpolatedWith (Colour (0xff6a6a6a), lightness * 0.8f));
            g.drawLine (cx + ri * std::sin (a), cy - ri * std::cos (a), cx + ro * std::sin (a), cy - ro * std::cos (a), small ? 1.0f : 1.3f);
        }
        g.setColour (Colour (0xff000000));
        g.drawEllipse (cx - R, cy - R, 2 * R, 2 * R, 1.0f);
        // white index line on the skirt
        g.setColour (Colour (0xfff4f4f4));
        g.drawLine (cx + R * 0.72f * std::sin (ang), cy - R * 0.72f * std::cos (ang),
                    cx + (R - 1.0f) * std::sin (ang), cy - (R - 1.0f) * std::cos (ang), small ? 1.6f : 2.2f);
    }

    // machined cap
    {
        const float r = R * 0.68f;
        juce::ColourGradient cap (pal.capTint.brighter (0.35f), cx - r, cy - r, pal.capTint.darker (0.55f), cx + r, cy + r, false);
        cap.addColour (0.5, pal.capTint);
        g.setGradientFill (cap);
        g.fillEllipse (cx - r, cy - r, 2 * r, 2 * r);
        // concentric machining rings
        for (float rr = r * 0.15f; rr < r; rr += juce::jmax (1.2f, r * 0.07f))
        {
            g.setColour (juce::Colours::white.withAlpha (0.05f));
            g.drawEllipse (cx - rr, cy - rr, 2 * rr, 2 * rr, 0.6f);
        }
        // specular highlight
        juce::ColourGradient hl (juce::Colours::white.withAlpha (0.55f), cx - r * 0.35f, cy - r * 0.45f,
                                 juce::Colours::white.withAlpha (0.0f), cx - r * 0.35f + r * 0.9f, cy - r * 0.45f + r * 0.9f, true);
        g.setGradientFill (hl);
        g.fillEllipse (cx - r, cy - r, 2 * r, 2 * r);
        g.setColour (juce::Colours::black.withAlpha (0.6f));
        g.drawEllipse (cx - r, cy - r, 2 * r, 2 * r, 0.9f);
        // pointer
        g.setColour (Colour (0xff111111));
        g.drawLine (cx + r * 0.18f * std::sin (ang), cy - r * 0.18f * std::cos (ang),
                    cx + r * 0.86f * std::sin (ang), cy - r * 0.86f * std::cos (ang), small ? 1.6f : 2.4f);
    }

    if (s.isMouseOverOrDragging())
    {
        g.setColour (kAmber.withAlpha (0.18f));
        g.drawEllipse (cx - R - 1.5f, cy - R - 1.5f, 2 * R + 3, 2 * R + 3, 1.5f);
    }
}

Knob::Knob (bool small) : smallKnob (small)
{
    setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    setTextBoxStyle (juce::Slider::TextBoxBelow, false, small ? 56 : 78, 16);
    setRotaryParameters (juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f, true);
    setMouseDragSensitivity (220);
    setVelocityBasedMode (false);
    setScrollWheelEnabled (true);
}

// ================================================================ LED push button
LedButton::LedButton (const juce::String& label, Colour ledColour) : juce::Button (label), led (ledColour)
{
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
}

void LedButton::paintButton (juce::Graphics& g, bool over, bool down)
{
    auto r = getLocalBounds().toFloat().reduced (1.5f);
    // recess
    g.setColour (juce::Colours::black.withAlpha (0.45f));
    g.fillRoundedRectangle (r.translated (0, 1.5f), 4.0f);
    // metal cap
    const float dn = down ? 1.0f : 0.0f;
    auto cap = r.translated (0, dn).reduced (0, dn * 0.5f);
    juce::ColourGradient cg (Colour (0xff4a4c50).brighter (over ? 0.15f : 0.0f), cap.getX(), cap.getY(),
                             Colour (0xff1c1d20), cap.getX(), cap.getBottom(), false);
    g.setGradientFill (cg);
    g.fillRoundedRectangle (cap, 4.0f);
    g.setColour (juce::Colours::white.withAlpha (0.16f));
    g.drawLine (cap.getX() + 4, cap.getY() + 1.0f, cap.getRight() - 4, cap.getY() + 1.0f, 1.0f);
    g.setColour (juce::Colours::black);
    g.drawRoundedRectangle (cap, 4.0f, 1.0f);

    const bool hasLed = led.getAlpha() > 0;
    const bool lit = getToggleState() && (! blink || blinkPhase);
    auto textArea = cap.reduced (6.0f, 0);
    if (hasLed)
    {
        const float lr = juce::jmin (4.5f, cap.getHeight() * 0.16f);
        const float lx = cap.getX() + 10.0f, ly = cap.getCentreY();
        if (lit)
        {
            juce::ColourGradient glow (led.withAlpha (0.55f), lx, ly, led.withAlpha (0.0f), lx + lr * 3.2f, ly, true);
            g.setGradientFill (glow);
            g.fillEllipse (lx - lr * 3.2f, ly - lr * 3.2f, lr * 6.4f, lr * 6.4f);
        }
        juce::ColourGradient lg (lit ? led.brighter (0.6f) : led.darker (2.2f).withAlpha (0.9f), lx - lr * 0.4f, ly - lr * 0.5f,
                                 lit ? led : led.darker (3.5f), lx + lr, ly + lr, true);
        g.setGradientFill (lg);
        g.fillEllipse (lx - lr, ly - lr, 2 * lr, 2 * lr);
        g.setColour (juce::Colours::black.withAlpha (0.8f));
        g.drawEllipse (lx - lr, ly - lr, 2 * lr, 2 * lr, 0.8f);
        g.setColour (juce::Colours::white.withAlpha (lit ? 0.8f : 0.25f));
        g.fillEllipse (lx - lr * 0.45f, ly - lr * 0.6f, lr * 0.6f, lr * 0.45f);
        textArea = textArea.withTrimmedLeft (12.0f);
    }
    g.setColour (lit ? Colour (0xfff6f2ea) : Colour (0xffc8c4bc));
    g.setFont (ui::font (juce::jmin (12.5f, cap.getHeight() * 0.42f), true, 0.06f));
    g.drawFittedText (getButtonText(), textArea.toNearestInt(), juce::Justification::centred, 1, 0.8f);
}

// ================================================================ LED meter
void LedMeter::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour (Colour (0xff0b0b0b));
    g.fillRoundedRectangle (r, 2.5f);
    const float gap = 2.0f, segW = (r.getWidth() - 4 - gap * (numSeg - 1)) / numSeg;
    const float frac = juce::jlimit (0.0f, 1.0f, (value - lo) / (hi - lo));
    const int litN = (int) std::ceil (frac * numSeg - 0.0001f);
    for (int i = 0; i < numSeg; ++i)
    {
        const int idx = reversed ? numSeg - 1 - i : i;
        const Rectangle<float> s (r.getX() + 2 + i * (segW + gap), r.getY() + 2, segW, r.getHeight() - 4);
        Colour c = colourFor ? colourFor (idx, numSeg) : kPhosphor;
        const bool lit = idx < litN;
        if (lit)
        {
            g.setColour (c.withAlpha (0.35f));
            g.fillRoundedRectangle (s.expanded (1.5f), 2.0f);
            juce::ColourGradient lg (c.brighter (0.5f), s.getCentreX(), s.getY(), c, s.getCentreX(), s.getBottom(), false);
            g.setGradientFill (lg);
        }
        else g.setColour (c.darker (2.6f).withAlpha (0.85f));
        g.fillRoundedRectangle (s, 1.2f);
    }
}

// ================================================================ readout
void Readout::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (3.0f);
    drawGlass (g, r, 4.0f);
    g.setColour (kPhosphorDim);
    g.setFont (ui::font (9.5f, true, 0.12f));
    g.drawText (caption, r.reduced (7, 3).withHeight (12), juce::Justification::topLeft);
    g.setColour (kPhosphor);
    g.setFont (ui::monoFont (size));
    auto vr = r.reduced (7, 2).withTrimmedTop (size > 18 ? 12.0f : 10.0f);
    if (subText.isNotEmpty())
    {
        g.drawText (value, vr, juce::Justification::centredLeft);
        g.setColour (kPhosphorDim);
        g.setFont (ui::monoFont (11.0f));
        g.drawText (subText, vr, juce::Justification::centredRight);
    }
    else g.drawText (value, vr, juce::Justification::centredRight);
    drawGlassReflection (g, r, 4.0f);
}

// ================================================================ EQ screen
static constexpr double kFMin = 20.0, kFMax = 20000.0, kDbRange = 13.0;

float EqScreen::xForFreq (double f) const
{
    const auto r = getLocalBounds().toFloat().reduced (8.0f, 6.0f);
    return r.getX() + (float) (std::log (f / kFMin) / std::log (kFMax / kFMin)) * r.getWidth();
}
double EqScreen::freqForX (float x) const
{
    const auto r = getLocalBounds().toFloat().reduced (8.0f, 6.0f);
    return kFMin * std::pow (kFMax / kFMin, juce::jlimit (0.0, 1.0, (double) ((x - r.getX()) / r.getWidth())));
}
float EqScreen::yForDb (double db) const
{
    const auto r = getLocalBounds().toFloat().reduced (8.0f, 8.0f);
    return r.getCentreY() - (float) (db / kDbRange) * r.getHeight() * 0.5f;
}
double EqScreen::dbForY (float y) const
{
    const auto r = getLocalBounds().toFloat().reduced (8.0f, 8.0f);
    return (r.getCentreY() - y) / (r.getHeight() * 0.5f) * kDbRange;
}

void EqScreen::refresh()
{
    const auto p = proc.currentParams();
    bool same = ! first && p.era == shown.era && p.genre == shown.genre && p.style == shown.style
                && p.amount == shown.amount && p.eqOn == shown.eqOn;
    for (int b = 0; b < kNumBands && same; ++b)
        same = p.bands[(size_t) b].freq == shown.bands[(size_t) b].freq && p.bands[(size_t) b].q == shown.bands[(size_t) b].q
            && p.bands[(size_t) b].gainDb == shown.bands[(size_t) b].gainDb;
    if (same) return;
    first = false;
    shown = p;
    const int n = juce::jmax (2, getWidth());
    total.resize ((size_t) n); profile.resize ((size_t) n);
    for (int i = 0; i < n; ++i)
    {
        const double f = freqForX ((float) i);
        double prof = 0;
        total[(size_t) i] = (float) eqCurveDb (p, f, 48000.0, &prof);
        profile[(size_t) i] = (float) prof;
    }
    repaint();
}

void EqScreen::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    drawGlass (g, r);
    // grid
    g.setFont (ui::font (9.0f, true));
    for (double f : { 20.0, 50.0, 100.0, 200.0, 500.0, 1000.0, 2000.0, 5000.0, 10000.0, 20000.0 })
    {
        const float x = xForFreq (f);
        g.setColour (kPhosphor.withAlpha (0.10f));
        g.drawVerticalLine ((int) x, r.getY() + 4, r.getBottom() - 4);
        g.setColour (kPhosphorDim);
        const juce::String t = f >= 1000 ? juce::String ((int) (f / 1000)) + "k" : juce::String ((int) f);
        g.drawText (t, Rectangle<float> (x - 15, r.getBottom() - 14, 30, 11), juce::Justification::centred);
    }
    for (double db : { -12.0, -6.0, 0.0, 6.0, 12.0 })
    {
        const float y = yForDb (db);
        g.setColour (kPhosphor.withAlpha (db == 0.0 ? 0.25f : 0.10f));
        g.drawHorizontalLine ((int) y, r.getX() + 4, r.getRight() - 4);
        if (std::abs (db) > 7.0) continue;
        g.setColour (kPhosphorDim);
        g.drawText ((db > 0 ? "+" : "") + juce::String ((int) db), Rectangle<float> (r.getX() + 4, y - 6, 24, 12), juce::Justification::centredLeft);
    }
    if (total.empty()) return;

    juce::Path tp, pp, fill;
    for (size_t i = 0; i < total.size(); ++i)
    {
        const float x = (float) i, yt = yForDb (juce::jlimit (-kDbRange, kDbRange, (double) total[i]));
        const float yp = yForDb (juce::jlimit (-kDbRange, kDbRange, (double) profile[i]));
        if (i == 0) { tp.startNewSubPath (x, yt); pp.startNewSubPath (x, yp); fill.startNewSubPath (x, yForDb (0)); }
        tp.lineTo (x, yt); pp.lineTo (x, yp); fill.lineTo (x, yt);
    }
    fill.lineTo ((float) total.size() - 1, yForDb (0)); fill.closeSubPath();
    g.setColour (kAmber.withAlpha (0.14f));
    g.fillPath (fill);
    g.setColour (Colour (0xff59c7ff).withAlpha (0.65f));
    juce::Path dashed; const float dash[] = { 4.0f, 3.0f };
    juce::PathStrokeType (1.2f).createDashedStroke (dashed, pp, dash, 2);
    g.fillPath (dashed);
    g.setColour (kAmber.withAlpha (0.35f));
    g.strokePath (tp, juce::PathStrokeType (4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour (kAmber);
    g.strokePath (tp, juce::PathStrokeType (1.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // band nodes
    for (int b = 0; b < kNumBands; ++b)
    {
        const auto& bp = shown.bands[(size_t) b];
        const float x = xForFreq (bp.freq), y = yForDb (shown.eqOn ? bp.gainDb : 0.0f);
        const bool active = shown.eqOn && std::abs (bp.gainDb) > 0.05f;
        g.setColour (Colour (0xff050505));
        g.fillEllipse (x - 8, y - 8, 16, 16);
        g.setColour (active ? kAmber : kPhosphorDim);
        g.drawEllipse (x - 8, y - 8, 16, 16, b == dragBand ? 2.2f : 1.4f);
        g.setFont (ui::font (10.0f, true));
        g.drawText (juce::String (b + 1), Rectangle<float> (x - 8, y - 8, 16, 16), juce::Justification::centred);
    }
    // legend
    g.setFont (ui::font (9.0f, true, 0.1f));
    g.setColour (kAmber);
    g.drawText ("TOTAL", Rectangle<float> (r.getRight() - 150, r.getY() + 6, 60, 11), juce::Justification::centredRight);
    g.setColour (Colour (0xff59c7ff));
    g.drawText ("PROFILE", Rectangle<float> (r.getRight() - 84, r.getY() + 6, 70, 11), juce::Justification::centredRight);
    drawGlassReflection (g, r);
}

int EqScreen::nodeAt (juce::Point<float> pt) const
{
    int best = -1; float bd = 14.0f;
    for (int b = 0; b < kNumBands; ++b)
    {
        const auto& bp = shown.bands[(size_t) b];
        const float d = pt.getDistanceFrom ({ xForFreq (bp.freq), yForDb (shown.eqOn ? bp.gainDb : 0.0f) });
        if (d < bd) { bd = d; best = b; }
    }
    return best;
}

void EqScreen::mouseDown (const juce::MouseEvent& e)
{
    dragBand = nodeAt (e.position);
    if (dragBand < 0) return;
    for (auto id : { ids::bandFreq (dragBand), ids::bandGain (dragBand) })
        if (auto* prm = proc.apvts.getParameter (id)) prm->beginChangeGesture();
    repaint();
}

void EqScreen::mouseDrag (const juce::MouseEvent& e)
{
    if (dragBand < 0) return;
    const auto& s = bandSpecs()[(size_t) dragBand];
    const double f = juce::jlimit ((double) s.minFreq, (double) s.maxFreq, freqForX (e.position.x));
    const double db = juce::jlimit (-(double) kMaxBandGainDb, (double) kMaxBandGainDb, dbForY (e.position.y));
    if (auto* prm = proc.apvts.getParameter (ids::bandFreq (dragBand))) prm->setValueNotifyingHost (prm->convertTo0to1 ((float) f));
    if (auto* prm = proc.apvts.getParameter (ids::bandGain (dragBand))) prm->setValueNotifyingHost (prm->convertTo0to1 ((float) db));
}

void EqScreen::mouseUp (const juce::MouseEvent&)
{
    if (dragBand < 0) return;
    for (auto id : { ids::bandFreq (dragBand), ids::bandGain (dragBand) })
        if (auto* prm = proc.apvts.getParameter (id)) prm->endChangeGesture();
    dragBand = -1;
    repaint();
}

void EqScreen::mouseDoubleClick (const juce::MouseEvent& e)
{
    const int b = nodeAt (e.position);
    if (b < 0) return;
    if (auto* prm = proc.apvts.getParameter (ids::bandGain (b)))
    {
        prm->beginChangeGesture();
        prm->setValueNotifyingHost (prm->getDefaultValue());
        prm->endChangeGesture();
    }
}

void EqScreen::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w)
{
    const int b = nodeAt (e.position);
    if (b < 0) return;
    if (auto* prm = proc.apvts.getParameter (ids::bandQ (b)))
    {
        const float q = juce::jlimit (kMinQ, kMaxQ, shown.bands[(size_t) b].q * std::pow (1.25f, w.deltaY * 4.0f));
        prm->beginChangeGesture();
        prm->setValueNotifyingHost (prm->convertTo0to1 (q));
        prm->endChangeGesture();
    }
}

// ================================================================ profile screen
void ProfileScreen::refresh()
{
    const auto p = proc.currentParams();
    const juce::String k = juce::String (p.era) + "/" + juce::String (p.genre) + "/" + juce::String (p.style) + "/"
                         + juce::String (p.amount) + "/" + juce::String (p.targetLufs);
    if (k != key) { key = k; repaint(); }
}

void ProfileScreen::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    drawGlass (g, r);
    const auto p = proc.currentParams();
    const auto pr = makeProfile (p.era, p.genre, p.style, p.amount);
    const auto pr1 = makeProfile (p.era, p.genre, p.style, 1.0f);
    auto t = r.reduced (10.0f, 8.0f);
    g.setColour (kPhosphorDim);
    g.setFont (ui::font (9.5f, true, 0.12f));
    g.drawText ("ACTIVE PROFILE", t.removeFromTop (12), juce::Justification::centredLeft);
    g.setColour (kPhosphor);
    g.setFont (ui::font (13.0f, true, 0.05f));
    g.drawText (juce::String (eraName (p.era)).toUpperCase() + "  " + juce::String (genreName (p.genre)).toUpperCase(),
                t.removeFromTop (17), juce::Justification::centredLeft);
    g.drawText (juce::String (styleName (p.style)).toUpperCase(), t.removeFromTop (17), juce::Justification::centredLeft);
    g.setFont (ui::monoFont (10.5f, false));
    g.setColour (kPhosphor.withAlpha (0.85f));
    auto line = [&] (const juce::String& a) { g.drawText (a, t.removeFromTop (14), juce::Justification::centredLeft); };
    line ("SUGGESTED " + juce::String (pr1.suggestedLufs, 1) + " LUFS");
    line ("GLUE " + juce::String (juce::roundToInt (pr.glue * 100)) + "%  DRIVE " + juce::String (pr.driveDb, 1) + "dB");
    line ("WIDTH x" + juce::String (pr.width, 2) + (pr1.monoBassHz > 0 ? "  MONO<" + juce::String ((int) pr1.monoBassHz) : juce::String()));
    drawGlassReflection (g, r);
}

// ================================================================ vectorscope
void Vectorscope::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    drawGlass (g, r, 6.0f);
    const float cx = r.getCentreX(), cy = r.getCentreY(), R = r.getWidth() * 0.44f;
    g.setColour (kPhosphor.withAlpha (0.13f));
    g.drawEllipse (cx - R, cy - R, 2 * R, 2 * R, 1.0f);
    g.drawEllipse (cx - R * 0.5f, cy - R * 0.5f, R, R, 0.8f);
    g.drawLine (cx, cy - R, cx, cy + R, 1.0f);           // M (mono)
    g.drawLine (cx - R, cy, cx + R, cy, 1.0f);           // S
    const float d = R * 0.7071f;
    g.setColour (kPhosphor.withAlpha (0.22f));
    g.drawLine (cx - d, cy - d, cx + d, cy + d, 1.0f);   // L axis
    g.drawLine (cx + d, cy - d, cx - d, cy + d, 1.0f);   // R axis
    g.setColour (kPhosphorDim);
    g.setFont (ui::font (10.0f, true));
    g.drawText ("L", Rectangle<float> (cx - d - 14, cy - d - 14, 12, 12), juce::Justification::centred);
    g.drawText ("R", Rectangle<float> (cx + d + 2, cy - d - 14, 12, 12), juce::Justification::centred);
    g.drawText ("M", Rectangle<float> (cx - 6, r.getY() + 2, 12, 11), juce::Justification::centred);
    g.drawText ("+S", Rectangle<float> (r.getX() + 3, cy - 13, 18, 11), juce::Justification::centredLeft);
    g.drawText ("-S", Rectangle<float> (r.getRight() - 21, cy - 13, 18, 11), juce::Justification::centredRight);

    // points: newest brightest
    auto& core = proc.core;
    const int w = core.scopeWrite.load (std::memory_order_acquire);
    constexpr int N = 1536;
    float peak = 1e-4f;
    for (int i = 0; i < N; ++i)
    {
        const int idx = (w - 1 - i + kScopeSize) % kScopeSize;
        peak = juce::jmax (peak, std::abs (core.scopeL[(size_t) idx].load (std::memory_order_relaxed)),
                                 std::abs (core.scopeR[(size_t) idx].load (std::memory_order_relaxed)));
    }
    // gentle auto-zoom so quiet material is still visible (up to +12 dB)
    const float zoom = juce::jlimit (1.0f, 4.0f, 0.9f / peak);
    g.saveState();
    g.reduceClipRegion (r.reduced (2.0f).toNearestInt());
    for (int i = N - 1; i >= 0; --i)
    {
        const int idx = (w - 1 - i + kScopeSize) % kScopeSize;
        const float l = core.scopeL[(size_t) idx].load (std::memory_order_relaxed) * zoom;
        const float rr = core.scopeR[(size_t) idx].load (std::memory_order_relaxed) * zoom;
        const float x = cx + (rr - l) * 0.7071f * R, y = cy - (l + rr) * 0.7071f * R;
        const float age = (float) i / N;
        g.setColour (kPhosphor.withAlpha (0.75f * (1.0f - age) + 0.06f));
        g.fillRect (x - 0.8f, y - 0.8f, 1.6f, 1.6f);
    }
    g.restoreState();
    drawGlassReflection (g, r, 6.0f);
}

// ================================================================ correlation meter
void CorrelationMeter::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (3.0f);
    drawGlass (g, r, 4.0f);
    g.setColour (kPhosphorDim);
    g.setFont (ui::font (9.5f, true, 0.12f));
    g.drawText ("PHASE CORRELATION", r.reduced (7, 3).withHeight (11), juce::Justification::topLeft);
    auto bar = r.reduced (10.0f, 0).withTrimmedTop (17).withHeight (8);
    // zones
    auto zone = [&] (float a, float b, Colour c) {
        const float x0 = bar.getX() + (a + 1) * 0.5f * bar.getWidth(), x1 = bar.getX() + (b + 1) * 0.5f * bar.getWidth();
        g.setColour (c.withAlpha (0.25f));
        g.fillRect (Rectangle<float> (x0, bar.getY(), x1 - x0, bar.getHeight()));
    };
    zone (-1.0f, 0.0f, Colour (0xffff4a3a));
    zone (0.0f, 0.5f, Colour (0xffffb02e));
    zone (0.5f, 1.0f, kPhosphor);
    g.setColour (kPhosphorDim);
    g.setFont (ui::font (8.5f, true));
    for (auto [v, t] : std::initializer_list<std::pair<float, const char*>> { { -1.0f, "-1" }, { 0.0f, "0" }, { 1.0f, "+1" } })
    {
        const float x = bar.getX() + (v + 1) * 0.5f * bar.getWidth();
        g.drawText (t, Rectangle<float> (x - 9, bar.getBottom() + 1, 18, 9), juce::Justification::centred);
    }
    if (! silent)
    {
        const float x = bar.getX() + (juce::jlimit (-1.0f, 1.0f, value) + 1) * 0.5f * bar.getWidth();
        const Colour c = value >= 0.5f ? kPhosphor : value >= 0.0f ? Colour (0xffffb02e) : Colour (0xffff4a3a);
        g.setColour (c.withAlpha (0.4f));
        g.fillRect (x - 3.5f, bar.getY() - 3, 7.0f, bar.getHeight() + 6);
        g.setColour (c);
        g.fillRect (x - 1.5f, bar.getY() - 2, 3.0f, bar.getHeight() + 4);
    }
    drawGlassReflection (g, r, 4.0f);
}

// ================================================================ loudness screen
static juce::String lufsStr (float v) { return v <= -99.0f ? juce::String ("--.-") : juce::String (v, 1); }

void LoudnessScreen::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    drawGlass (g, r);
    auto& m = proc.core.meters;
    const auto p = proc.currentParams();
    const float mom = m.momentary.load(), st = m.shortTerm.load(), in = m.integrated.load(), tpk = m.truePeakMaxDb.load();

    auto top = r.reduced (12.0f, 8.0f).removeFromTop (58);
    const float cw = top.getWidth() / 4.0f;
    struct Cell { const char* cap; juce::String val; const char* unit; Colour c; };
    const bool tpOver = tpk > p.ceilingDb + 0.05f;
    const Cell cells[] = {
        { "MOMENTARY", lufsStr (mom), "LUFS", kPhosphor },
        { "SHORT-TERM", lufsStr (st), "LUFS", kPhosphor },
        { "INTEGRATED", lufsStr (in), "LUFS", kAmber },
        { "TRUE PEAK", tpk <= -99.0f ? juce::String ("--.-") : juce::String (tpk, 1), "dBTP", tpOver ? Colour (0xffff4a3a) : kPhosphor },
    };
    for (int i = 0; i < 4; ++i)
    {
        auto c = top.withX (top.getX() + i * cw).withWidth (cw - 8);
        g.setColour (kPhosphorDim);
        g.setFont (ui::font (9.5f, true, 0.12f));
        g.drawText (cells[i].cap, c.removeFromTop (12), juce::Justification::centredLeft);
        g.setColour (cells[i].c);
        g.setFont (ui::monoFont (28.0f));
        auto vr = c.removeFromTop (32);
        g.drawText (cells[i].val, vr, juce::Justification::centredLeft);
        g.setColour (kPhosphorDim);
        g.setFont (ui::font (9.5f, true));
        g.drawText (cells[i].unit, c, juce::Justification::centredLeft);
        if (i > 0)
        {
            g.setColour (kPhosphor.withAlpha (0.12f));
            g.drawVerticalLine ((int) (top.getX() + i * cw - 6), top.getY() + 2, top.getBottom() - 2);
        }
    }

    // horizontal short-term meter with target marker
    auto bar = Rectangle<float> (r.getX() + 14, r.getY() + 84, r.getWidth() - 28, 14);
    const float lo = -36.0f, hi = 0.0f;
    auto xFor = [&] (float v) { return bar.getX() + juce::jlimit (0.0f, 1.0f, (v - lo) / (hi - lo)) * bar.getWidth(); };
    g.setColour (Colour (0xff0e120f));
    g.fillRect (bar);
    if (st > lo)
    {
        juce::ColourGradient cg (kPhosphorDim, bar.getX(), 0, kPhosphor, xFor (p.targetLufs), 0, false);
        cg.addColour (1.0, Colour (0xffff4a3a));
        g.setGradientFill (cg);
        g.fillRect (bar.withRight (xFor (st)).reduced (0, 2));
    }
    if (mom > lo)
    {
        g.setColour (juce::Colours::white.withAlpha (0.7f));
        g.fillRect (xFor (mom) - 1.0f, bar.getY(), 2.0f, bar.getHeight());
    }
    g.setColour (kPhosphor.withAlpha (0.4f));
    g.setFont (ui::font (8.5f, true));
    for (float v = lo; v <= hi; v += 6.0f)
    {
        const float x = xFor (v);
        g.drawVerticalLine ((int) x, bar.getBottom(), bar.getBottom() + 3);
        g.drawText (juce::String ((int) v), Rectangle<float> (x - 12, bar.getBottom() + 3, 24, 10), juce::Justification::centred);
    }
    const float tx = xFor (p.targetLufs);
    juce::Path tri; tri.addTriangle (tx - 5, bar.getY() - 7, tx + 5, bar.getY() - 7, tx, bar.getY() - 1);
    g.setColour (kAmber); g.fillPath (tri);
    g.fillRect (tx - 0.75f, bar.getY(), 1.5f, bar.getHeight());
    g.setFont (ui::font (9.0f, true, 0.08f));
    g.drawText ("TARGET " + juce::String (p.targetLufs, 1), Rectangle<float> (tx + 6, bar.getY() - 13, 90, 11), juce::Justification::centredLeft);

    // status line
    auto status = Rectangle<float> (r.getX() + 14, r.getBottom() - 28, r.getWidth() - 28, 18);
    g.setFont (ui::monoFont (11.5f, false));
    const int ms = proc.core.getMatchState();
    juce::String msg;
    if (p.bypass) { g.setColour (Colour (0xffffb02e)); msg = "BYPASSED - you are hearing the unprocessed signal"; }
    else if (ms == MasteringCore::Matching)
    {
        g.setColour (kPhosphor);
        msg = "MATCHING to " + juce::String (p.targetLufs, 1) + " LUFS ... gain "
             + (proc.core.getMatchGainDb() >= 0 ? "+" : "") + juce::String (proc.core.getMatchGainDb(), 1) + " dB  ("
             + juce::String (juce::roundToInt (proc.core.getMatchProgress() * 30.0f)) + " / 30 s)";
    }
    else if (in > -99.0f)
    {
        const float d = in - p.targetLufs;
        g.setColour (std::abs (d) <= 1.0f ? kPhosphor : kAmber);
        msg = "INTEGRATED " + juce::String (in, 1) + " LUFS  -  " + juce::String (std::abs (d), 1)
             + (std::abs (d) < 0.05f ? " LU: on target" : d > 0 ? " LU above target" : " LU below target");
    }
    else { g.setColour (kPhosphorDim); msg = "Press MATCH and play the loudest part of the song"; }
    g.drawText (msg, status, juce::Justification::centredLeft);
    drawGlassReflection (g, r);
}

// ================================================================ instructions
void InstructionsOverlay::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour (juce::Colours::black.withAlpha (0.55f));
    g.fillAll();
    auto panel = r.reduced (190.0f, 150.0f);
    drawGlass (g, panel, 8.0f);
    auto t = panel.reduced (30.0f, 22.0f);
    g.setColour (kPhosphor);
    g.setFont (ui::font (20.0f, true, 0.12f));
    g.drawText ("KEYSTONE  -  QUICK INSTRUCTIONS", t.removeFromTop (28), juce::Justification::centredLeft);
    t.removeFromTop (8);
    const char* lines[] = {
        "1  Put Keystone last on your master bus (after any other processing).",
        "2  PROFILE: pick an ERA, a GENRE and a STYLE. Each choice adds a gentle tone curve, glue,",
        "   colour and width, and sets TARGET (and MONO BASS) to a suggested value. AMOUNT scales it all.",
        "3  EQUALIZER: seven bands, each with GAIN, FREQ and Q. They work on top of the profile.",
        "   Drag the numbered dots on the screen; scroll over a dot for Q; double-click resets its gain.",
        "4  STEREO SPREAD: 100 % leaves the image as it is, 0 % is mono, 200 % is twice as wide.",
        "   MONO BASS keeps the lows centred. Watch the PHASE LEDs: GOOD, MODERATE or OUT OF PHASE.",
        "5  LOUDNESS: set TARGET, press MATCH and play the loudest section for 10-20 s, press MATCH",
        "   again. GAIN is set for you. CEILING is the highest true peak the limiter lets through.",
        "6  Compare with BYPASS: the latency stays the same, so the switch is seamless.",
        "",
        "Knobs: drag up or down, double-click to reset, click the number to type a value.",
        "FINISH (bottom left) changes the faceplate colour. Right-click the faceplate for the same menu.",
        "",
        "Click anywhere to close.",
    };
    g.setFont (ui::font (14.0f, false));
    for (auto* l : lines)
    {
        g.setColour (juce::String (l).startsWith ("Click") ? kPhosphorDim : kPhosphor.withAlpha (0.92f));
        g.drawText (l, t.removeFromTop (24), juce::Justification::centredLeft);
    }
    drawGlassReflection (g, panel, 8.0f);
}

// ================================================================ faceplate
Faceplate::Faceplate (KeystoneProcessor& p)
    : proc (p), eqScreen (p), profileScreen (p), scope (p), loudScreen (p)
{
    setSize (ui::kBaseW, ui::kBaseH);
    setLookAndFeel (&lnf);
    shownFinish = proc.getFinish();
    lnf.setFinish (shownFinish);

    // ---- profile selectors
    juce::StringArray eras, genres, styles;
    for (int i = 0; i < kNumEras; ++i) eras.add (juce::String (eraName (i)).toUpperCase());
    for (int i = 0; i < kNumGenres; ++i) genres.add (juce::String (genreName (i)).toUpperCase());
    for (int i = 0; i < kNumStyles; ++i) styles.add (juce::String (styleName (i)).toUpperCase());
    layoutChoice (eraBtns, ids::era, eras, Colour (0xffffb02e), geo::eraX, 2, eraAtt);
    layoutChoice (genreBtns, ids::genre, genres, Colour (0xffff4a3a), geo::genreX, 4, genreAtt);
    layoutChoice (styleBtns, ids::style, styles, Colour (0xff3aa8ff), geo::styleX, 4, styleAtt);
    addKnob (amount, ids::amount, geo::amount);

    // ---- EQ
    for (int b = 0; b < kNumBands; ++b)
    {
        const int cx = geo::bandX (b);
        gainK[(size_t) b].setName ("gain" + juce::String (b));
        addKnob (gainK[(size_t) b], ids::bandGain (b), { cx - 44, 442, 88, 96 });
        addKnob (freqK[(size_t) b], ids::bandFreq (b), { cx - 58, 556, 56, 64 });
        addKnob (qK[(size_t) b], ids::bandQ (b), { cx + 2, 556, 56, 64 });
    }
    addAndMakeVisible (eqScreen); eqScreen.setBounds (geo::eqScr);
    addAndMakeVisible (eqOnBtn); eqOnBtn.setBounds (geo::eqOn);
    eqOnBtn.setClickingTogglesState (true);
    eqOnAtt = std::make_unique<ButtonAtt> (proc.apvts, ids::eqOn, eqOnBtn);

    // ---- stereo
    addAndMakeVisible (scope); scope.setBounds (geo::scope);
    addKnob (widthK, ids::width, geo::width);
    addKnob (monoK, ids::monoBass, geo::mono);
    addAndMakeVisible (spreadReadout); spreadReadout.setBounds (geo::spread);
    addAndMakeVisible (sideMidReadout); sideMidReadout.setBounds (geo::sideMid);
    addAndMakeVisible (corr); corr.setBounds (geo::corr);
    for (auto* m : { &outL, &outR })
    {
        addAndMakeVisible (*m);
        m->colourFor = [] (int s, int n) { return s >= n - 1 ? Colour (0xffff4a3a) : s >= n - 4 ? Colour (0xffffb02e) : kPhosphor; };
    }
    outL.setBounds (geo::outL); outR.setBounds (geo::outR);

    // ---- loudness
    addKnob (targetK, ids::target, geo::target);
    addKnob (gainLoudK, ids::gain, geo::gain);
    addKnob (ceilingK, ids::ceiling, geo::ceiling);
    addAndMakeVisible (matchBtn); matchBtn.setBounds (geo::match);
    matchBtn.setBlink (true);
    matchBtn.onClick = [this] { if (proc.isMatching()) proc.stopMatch(); else proc.startMatch(); };
    addAndMakeVisible (resetBtn); resetBtn.setBounds (geo::reset);
    resetBtn.setLed (Colour (0x00000000));
    resetBtn.setButtonText ("RESET METER");
    resetBtn.onClick = [this] { proc.resetIntegrated(); };
    addAndMakeVisible (loudScreen); loudScreen.setBounds (geo::loudScr);
    addAndMakeVisible (grMeter); grMeter.setBounds (geo::gr);
    grMeter.colourFor = [] (int s, int n) { return s >= n * 3 / 4 ? Colour (0xffff4a3a) : s >= n / 2 ? Colour (0xffff7a1a) : Colour (0xffffb02e); };
    addAndMakeVisible (glueMeter); glueMeter.setBounds (geo::glue);
    glueMeter.colourFor = [] (int, int) { return Colour (0xffffb02e); };

    // ---- misc
    addAndMakeVisible (bypassBtn); bypassBtn.setBounds (geo::bypass);
    bypassBtn.setClickingTogglesState (true);
    bypassAtt = std::make_unique<ButtonAtt> (proc.apvts, ids::bypass, bypassBtn);
    addAndMakeVisible (helpBtn); helpBtn.setBounds (geo::help);
    helpBtn.onClick = [this] { instructions.setVisible (true); instructions.toFront (false); };
    addChildComponent (instructions); instructions.setBounds (getLocalBounds());

    applyFinish();
    tick();
}

Faceplate::~Faceplate()
{
    sliderAtts.clear();
    for (auto* k : { &amount, &widthK, &monoK, &targetK, &gainLoudK, &ceilingK }) k->setLookAndFeel (nullptr);
    for (int b = 0; b < kNumBands; ++b)
    {
        gainK[(size_t) b].setLookAndFeel (nullptr); freqK[(size_t) b].setLookAndFeel (nullptr); qK[(size_t) b].setLookAndFeel (nullptr);
    }
    setLookAndFeel (nullptr);
}

void Faceplate::addKnob (Knob& k, const juce::String& paramId, Rectangle<int> bounds)
{
    k.setLookAndFeel (&lnf); // set before the text box is made, so it gets the dark readout style
    addAndMakeVisible (k);
    k.setBounds (bounds);
    sliderAtts.push_back (std::make_unique<SliderAtt> (proc.apvts, paramId, k));
    if (auto* prm = proc.apvts.getParameter (paramId))
        k.setDoubleClickReturnValue (true, prm->convertFrom0to1 (prm->getDefaultValue()));
}

void Faceplate::layoutChoice (std::vector<std::unique_ptr<LedButton>>& btns, const juce::String& id,
                              const juce::StringArray& names, Colour led, int x0, int cols,
                              std::unique_ptr<juce::ParameterAttachment>& att)
{
    auto* prm = proc.apvts.getParameter (id);
    for (int i = 0; i < names.size(); ++i)
    {
        auto b = std::make_unique<LedButton> (names[i], led);
        b->setBounds (x0 + (i % cols) * geo::choiceDX, geo::choiceY + (i / cols) * geo::choiceDY, 88, 32);
        auto* raw = b.get();
        raw->onClick = [this, i, &att] {
            if (att) att->setValueAsCompleteGesture ((float) i);
            proc.applyProfileSuggestions();
        };
        addAndMakeVisible (*raw);
        btns.push_back (std::move (b));
    }
    att = std::make_unique<juce::ParameterAttachment> (*prm, [&btns] (float v) {
        const int sel = juce::roundToInt (v);
        for (int i = 0; i < (int) btns.size(); ++i) btns[(size_t) i]->setToggleState (i == sel, juce::dontSendNotification);
    });
    att->sendInitialUpdate();
}

void Faceplate::applyFinish()
{
    lnf.setFinish (shownFinish);
    repaint();
}

void Faceplate::showFinishMenu()
{
    juce::PopupMenu m;
    m.addSectionHeader ("FACEPLATE FINISH");
    for (int i = 0; i < kNumFinishes; ++i)
        m.addItem (i + 1, finishName ((Finish) i), true, (int) proc.getFinish() == i);
    juce::Component::SafePointer<Faceplate> safe (this);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this), [safe] (int r) {
        if (safe != nullptr && r > 0) { safe->proc.setFinish ((Finish) (r - 1), true); safe->tick(); }
    });
}

void Faceplate::mouseDown (const juce::MouseEvent& e)
{
    const auto pt = e.getPosition();
    for (int i = 0; i < kNumFinishes; ++i)
        if (geo::swatch (i).toFloat().getCentre().getDistanceFrom (pt.toFloat()) <= 12.0f) { proc.setFinish ((Finish) i, true); tick(); return; }
    if (e.mods.isPopupMenu() || geo::logo.contains (pt)) showFinishMenu();
}

void Faceplate::tick()
{
    if (proc.getFinish() != shownFinish) { shownFinish = proc.getFinish(); applyFinish(); }

    auto& m = proc.core.meters;
    eqScreen.refresh();
    profileScreen.refresh();
    scope.repaint();
    loudScreen.repaint();

    const float sd = m.spreadDb.load();
    const float effWidth = (float) dbToGain (sd) * 100.0f;
    spreadReadout.set (sd < -60.0f ? juce::String ("MONO") : (sd > 0.04f ? "+" : "") + juce::String (sd, 1) + " dB",
                       juce::String (juce::roundToInt (effWidth)) + " %");
    const float smd = m.sideMidDb.load();
    sideMidReadout.set (m.silent.load() || smd < -60.0f ? juce::String ("--.- dB") : juce::String (smd, 1) + " dB");

    corrValue = m.correlation.load(); corrSilent = m.silent.load();
    corr.setValue (corrValue, corrSilent);
    peakLDb = m.peakL.load(); peakRDb = m.peakR.load();
    outL.setValue (peakLDb); outR.setValue (peakRDb);
    grMeter.setValue (m.grDb.load());
    glueMeter.setValue (m.glueGrDb.load());

    const bool matching = proc.isMatching();
    if (++blinkCounter % 8 == 0) matchBtn.blinkPhase = ! matchBtn.blinkPhase;
    matchBtn.setToggleState (matching, juce::dontSendNotification);
    matchBtn.setButtonText (matching ? "STOP" : "MATCH");
    matchBtn.repaint();
    repaint (1170, 440, 200, 170); // phase LEDs + output numbers
}

void Faceplate::drawLabel (juce::Graphics& g, const juce::String& t, Rectangle<int> r, float size,
                           juce::Justification j, float kerning) const
{
    const auto& pal = ui::palette (shownFinish);
    g.setFont (ui::font (size, true, kerning));
    g.setColour (pal.engrave.withAlpha (0.55f));
    g.drawText (t, r.translated (0, 1), j, false);
    g.setColour (pal.letter);
    g.drawText (t, r, j, false);
}

void Faceplate::drawSection (juce::Graphics& g, Rectangle<int> r, const juce::String& title) const
{
    const auto& pal = ui::palette (shownFinish);
    auto rf = r.toFloat();
    g.setColour (pal.engrave.withAlpha (0.5f));
    g.drawRoundedRectangle (rf.translated (0.0f, 1.2f), 7.0f, 1.2f);
    g.setColour (pal.letter.withAlpha (0.55f));
    g.drawRoundedRectangle (rf, 7.0f, 1.2f);
    // title breaks the frame line
    const auto f = ui::font (13.0f, true, 0.22f);
    const float tw = juce::GlyphArrangement::getStringWidth (f, title) + 20.0f;
    auto tr = Rectangle<float> (rf.getX() + 18.0f, rf.getY() - 8.0f, tw, 16.0f);
    g.saveState();
    g.reduceClipRegion (tr.toNearestInt());
    g.drawImage (ui::brushedMetal (shownFinish), getLocalBounds().toFloat());
    g.restoreState();
    drawLabel (g, title, tr.toNearestInt(), 13.0f, juce::Justification::centred, 0.22f);
}

void Faceplate::drawScrew (juce::Graphics& g, float cx, float cy, float angle) const
{
    const float r = 9.0f;
    g.setColour (juce::Colours::black.withAlpha (0.45f));
    g.fillEllipse (cx - r - 1.5f, cy - r - 0.5f, 2 * r + 3, 2 * r + 3);
    juce::ColourGradient cg (Colour (0xffeeeeee), cx - r * 0.6f, cy - r * 0.6f, Colour (0xff6c6c6c), cx + r, cy + r, true);
    g.setGradientFill (cg);
    g.fillEllipse (cx - r, cy - r, 2 * r, 2 * r);
    g.setColour (juce::Colours::black.withAlpha (0.6f));
    g.drawEllipse (cx - r, cy - r, 2 * r, 2 * r, 0.8f);
    // Phillips cross
    for (float a : { angle, angle + juce::MathConstants<float>::halfPi })
    {
        const float dx = std::cos (a) * r * 0.72f, dy = std::sin (a) * r * 0.72f;
        g.setColour (juce::Colours::white.withAlpha (0.55f));
        g.drawLine (cx - dx + 0.6f, cy - dy + 0.9f, cx + dx + 0.6f, cy + dy + 0.9f, 2.4f);
        g.setColour (Colour (0xff2a2a2a));
        g.drawLine (cx - dx, cy - dy, cx + dx, cy + dy, 2.4f);
    }
    g.setColour (Colour (0xff1a1a1a));
    g.fillEllipse (cx - 1.6f, cy - 1.6f, 3.2f, 3.2f);
}

void Faceplate::drawPhaseLed (juce::Graphics& g, float cx, float cy, Colour on, bool lit, const juce::String& text) const
{
    const float r = 6.0f;
    if (lit)
    {
        juce::ColourGradient glow (on.withAlpha (0.6f), cx, cy, on.withAlpha (0.0f), cx + r * 3.0f, cy, true);
        g.setGradientFill (glow);
        g.fillEllipse (cx - r * 3, cy - r * 3, r * 6, r * 6);
    }
    g.setColour (Colour (0xff1a1a1a));
    g.fillEllipse (cx - r - 2, cy - r - 2, 2 * r + 4, 2 * r + 4); // bezel
    juce::ColourGradient lg (lit ? on.brighter (0.7f) : on.darker (2.4f), cx - r * 0.4f, cy - r * 0.5f,
                             lit ? on : on.darker (3.6f), cx + r, cy + r, true);
    g.setGradientFill (lg);
    g.fillEllipse (cx - r, cy - r, 2 * r, 2 * r);
    g.setColour (juce::Colours::white.withAlpha (lit ? 0.85f : 0.25f));
    g.fillEllipse (cx - r * 0.5f, cy - r * 0.6f, r * 0.7f, r * 0.5f);
    drawLabel (g, text, Rectangle<int> ((int) cx + 14, (int) cy - 8, 150, 16), 11.5f, juce::Justification::centredLeft, 0.12f);
}

void Faceplate::paint (juce::Graphics& g)
{
    const auto& pal = ui::palette (shownFinish);
    g.drawImage (ui::brushedMetal (shownFinish), getLocalBounds().toFloat());

    // bevelled plate edge
    auto b = getLocalBounds().toFloat();
    g.setColour (juce::Colours::white.withAlpha (0.18f));
    g.drawRect (b.reduced (1.0f), 1.5f);
    g.setColour (juce::Colours::black.withAlpha (0.45f));
    g.drawRect (b, 1.5f);

    // header
    g.setFont (ui::font (36.0f, true, 0.28f));
    g.setColour (pal.engrave.withAlpha (0.6f));
    g.drawText ("KEYSTONE", Rectangle<int> (40, 19, 330, 40), juce::Justification::centredLeft);
    g.setColour (pal.letter);
    g.drawText ("KEYSTONE", Rectangle<int> (40, 18, 330, 40), juce::Justification::centredLeft);
    drawLabel (g, "MASTERING SUITE", { 42, 56, 300, 16 }, 12.0f, juce::Justification::centredLeft, 0.42f);
    // keystone mark
    {
        juce::Path ks;
        const float x = 352, y = 24, w = 26, h = 34;
        ks.startNewSubPath (x, y); ks.lineTo (x + w, y); ks.lineTo (x + w * 0.78f, y + h); ks.lineTo (x + w * 0.22f, y + h); ks.closeSubPath();
        g.setColour (pal.engrave.withAlpha (0.6f)); g.strokePath (ks, juce::PathStrokeType (2.2f), juce::AffineTransform::translation (0, 1));
        g.setColour (pal.letter); g.strokePath (ks, juce::PathStrokeType (2.2f));
        g.drawLine (x + w * 0.5f, y + 6, x + w * 0.5f, y + h - 6, 1.6f);
    }
    {
        // [bear] HUMBLE BEXAR AUDIO: cream-outline bear on Gunmetal Blue and Polished Enamel Black
        const bool darkFinish = shownFinish == Finish::GunmetalBlue || shownFinish == Finish::EnamelBlack;
        bexar::drawBearBeforeLabel (g, "HUMBLE BEXAR AUDIO", ui::font (18.0f, true, 0.26f), { 860, 20, 492, 26 },
                                    juce::Justification::centredRight, darkFinish);
    }
    drawLabel (g, "HUMBLE BEXAR AUDIO", { 860, 20, 492, 26 }, 18.0f, juce::Justification::centredRight, 0.26f);

    // sections
    drawSection (g, geo::profile, "PROFILE");
    drawSection (g, geo::eq, "EQUALIZER");
    drawSection (g, geo::stereo, "STEREO SPREAD");
    drawSection (g, geo::loudness, "LOUDNESS");

    // profile group labels
    drawLabel (g, "ERA", { geo::eraX, 102, 180, 16 }, 11.5f, juce::Justification::centredLeft, 0.25f);
    drawLabel (g, "GENRE", { geo::genreX, 102, 370, 16 }, 11.5f, juce::Justification::centredLeft, 0.25f);
    drawLabel (g, "STYLE", { geo::styleX, 102, 370, 16 }, 11.5f, juce::Justification::centredLeft, 0.25f);
    drawLabel (g, "AMOUNT", { geo::amount.getX(), 100, geo::amount.getWidth(), 16 }, 11.0f);
    for (int x : { geo::genreX - 16, geo::styleX - 16, geo::amount.getX() - 8 })
    {
        g.setColour (pal.letter.withAlpha (0.25f));
        g.drawVerticalLine (x, 106.0f, 222.0f);
        g.setColour (pal.engrave.withAlpha (0.35f));
        g.drawVerticalLine (x + 1, 106.0f, 222.0f);
    }

    // EQ column labels
    for (int bnd = 0; bnd < kNumBands; ++bnd)
    {
        const int cx = geo::bandX (bnd);
        drawLabel (g, juce::String (bnd + 1) + "  " + bandSpecs()[(size_t) bnd].shortName, { cx - 58, 424, 116, 16 }, 11.5f, juce::Justification::centred, 0.16f);
        drawLabel (g, "FREQ", { cx - 58, 543, 56, 12 }, 9.5f);
        drawLabel (g, "Q", { cx + 2, 543, 56, 12 }, 9.5f);
        if (bnd > 0)
        {
            g.setColour (pal.letter.withAlpha (0.18f));
            g.drawVerticalLine (cx - 60, 428.0f, 616.0f);
        }
    }
    drawLabel (g, "GAIN", { 34, 476, 40, 12 }, 9.0f);

    // stereo labels
    drawLabel (g, "SPREAD", { geo::width.getX(), 522, geo::width.getWidth(), 14 }, 10.5f);
    drawLabel (g, "MONO BASS", { geo::mono.getX() - 8, 522, geo::mono.getWidth() + 16, 14 }, 10.5f);
    drawLabel (g, "OUT L", { 1150, 535, 48, 16 }, 10.0f, juce::Justification::centredLeft);
    drawLabel (g, "OUT R", { 1150, 571, 48, 16 }, 10.0f, juce::Justification::centredLeft);

    // loudness labels
    drawLabel (g, "TARGET", { geo::target.getX(), 658, geo::target.getWidth(), 14 }, 11.0f);
    drawLabel (g, "GAIN", { geo::gain.getX(), 658, geo::gain.getWidth(), 14 }, 11.0f);
    drawLabel (g, "CEILING", { geo::ceiling.getX(), 658, geo::ceiling.getWidth(), 14 }, 11.0f);
    drawLabel (g, "LOUDNESS LEARN", { geo::match.getX() - 10, 662, geo::match.getWidth() + 20, 14 }, 9.5f);
    drawLabel (g, "INTEGRATED", { geo::reset.getX() - 10, 726, geo::reset.getWidth() + 20, 14 }, 9.5f);
    drawLabel (g, "LIMITER GAIN REDUCTION", { geo::gr.getX(), 672, geo::gr.getWidth(), 14 }, 10.0f, juce::Justification::centredLeft);
    drawLabel (g, "GLUE GAIN REDUCTION", { geo::glue.getX(), 728, geo::glue.getWidth(), 14 }, 10.0f, juce::Justification::centredLeft);
    for (auto [v, x] : std::initializer_list<std::pair<const char*, int>> { { "0", 0 }, { "3", 1 }, { "6", 2 }, { "9", 3 }, { "12 dB", 4 } })
        drawLabel (g, v, { geo::gr.getX() + x * (geo::gr.getWidth() - 20) / 4 - 4, geo::gr.getBottom() + 2, 30, 12 }, 9.0f, juce::Justification::centredLeft, 0.0f);
    for (auto [v, x] : std::initializer_list<std::pair<const char*, int>> { { "0", 0 }, { "1.5", 1 }, { "3", 2 }, { "4.5", 3 }, { "6 dB", 4 } })
        drawLabel (g, v, { geo::glue.getX() + x * (geo::glue.getWidth() - 20) / 4 - 4, geo::glue.getBottom() + 2, 30, 12 }, 9.0f, juce::Justification::centredLeft, 0.0f);
    drawLabel (g, "LATENCY " + juce::String (proc.getLatencySamples()) + " SAMPLES", { geo::glue.getX(), 796, geo::glue.getWidth(), 14 }, 9.0f, juce::Justification::centredLeft);

    // finish swatches (bottom left): small circles
    drawLabel (g, "FINISH", { 40, 856, 60, 16 }, 11.0f, juce::Justification::centredLeft, 0.22f);
    for (int i = 0; i < kNumFinishes; ++i)
    {
        const auto& sp = ui::palette ((Finish) i);
        auto s = geo::swatch (i).toFloat();
        g.setColour (juce::Colours::black.withAlpha (0.45f));
        g.fillEllipse (s.translated (0, 1.5f).expanded (0.5f));
        juce::Path circle; circle.addEllipse (s);
        if (sp.enamel)
        {
            juce::ColourGradient cg (sp.light, s.getX() + s.getWidth() * 0.3f, s.getY() + s.getHeight() * 0.25f,
                                     sp.dark, s.getRight(), s.getBottom(), true);
            cg.addColour (0.45, sp.base);
            g.setGradientFill (cg);
            g.fillPath (circle);
            g.setColour (juce::Colours::white.withAlpha (0.75f)); // gloss highlight
            g.fillEllipse (s.getX() + s.getWidth() * 0.22f, s.getY() + s.getHeight() * 0.14f, s.getWidth() * 0.34f, s.getHeight() * 0.2f);
        }
        else
        {
            juce::ColourGradient cg (sp.light, s.getX(), s.getY(), sp.dark, s.getRight(), s.getBottom(), false);
            cg.addColour (0.5, sp.base);
            g.setGradientFill (cg);
            g.fillPath (circle);
            g.saveState();
            g.reduceClipRegion (circle);
            for (int k = 0; k < 7; ++k) // brushed grain
            {
                g.setColour (juce::Colours::white.withAlpha (k % 2 ? 0.05f : 0.10f));
                g.drawHorizontalLine ((int) s.getY() + 2 + k * 3, s.getX(), s.getRight());
            }
            g.restoreState();
        }
        g.setColour (juce::Colours::black.withAlpha (0.7f));
        g.drawEllipse (s, 1.0f);
        if ((int) shownFinish == i)
        {
            g.setColour (kAmber);
            g.drawEllipse (s.expanded (3.0f), 2.0f);
        }
    }
    drawLabel (g, juce::String (finishName (shownFinish)).toUpperCase(), { geo::swatch (kNumFinishes - 1).getRight() + 14, 856, 280, 16 }, 10.0f,
               juce::Justification::centredLeft, 0.18f);

    // screws
    drawScrew (g, 22, 22, 0.4f);
    drawScrew (g, ui::kBaseW - 22.0f, 22, 1.1f);
    drawScrew (g, 22, ui::kBaseH - 22.0f, 0.9f);
    drawScrew (g, ui::kBaseW - 22.0f, ui::kBaseH - 22.0f, 0.2f);
}

void Faceplate::paintOverChildren (juce::Graphics& g)
{
    if (instructions.isVisible()) return;
    // phase LEDs (live)
    const bool good = ! corrSilent && corrValue >= 0.5f;
    const bool moderate = ! corrSilent && corrValue >= 0.0f && corrValue < 0.5f;
    const bool out = ! corrSilent && corrValue < 0.0f;
    drawPhaseLed (g, geo::ledX, geo::ledY0, Colour (0xff46e06a), good, "GOOD");
    drawPhaseLed (g, geo::ledX, geo::ledY0 + geo::ledDY, Colour (0xffffb02e), moderate, "MODERATE");
    drawPhaseLed (g, geo::ledX, geo::ledY0 + geo::ledDY * 2, Colour (0xffff3a30), out, "OUT OF PHASE");
    // output dB numbers
    auto num = [&] (float db, int y) {
        drawLabel (g, db <= -99.0f ? juce::String ("-inf") : juce::String (db, 1) + " dB", { 1200, y, 150, 14 }, 9.5f,
                   juce::Justification::centredRight, 0.0f);
    };
    num (peakLDb, geo::outL.getBottom() + 2);
    num (peakRDb, geo::outR.getBottom() + 2);
}

// ================================================================ editor
KeystoneEditor::KeystoneEditor (KeystoneProcessor& p) : AudioProcessorEditor (p), proc (p), face (p)
{
    addAndMakeVisible (face);
    setResizable (true, true);
    setResizeLimits (ui::kBaseW / 2, ui::kBaseH / 2, ui::kBaseW * 2, ui::kBaseH * 2);
    if (auto* c = getConstrainer()) c->setFixedAspectRatio ((double) ui::kBaseW / ui::kBaseH);
    setSize ((int) (ui::kBaseW * 0.9), (int) (ui::kBaseH * 0.9));
    startTimerHz (30);
}

KeystoneEditor::~KeystoneEditor() { stopTimer(); }

void KeystoneEditor::resized()
{
    const float s = (float) getWidth() / ui::kBaseW;
    face.setTransform (juce::AffineTransform::scale (s));
    face.setBounds (0, 0, ui::kBaseW, ui::kBaseH);
}
