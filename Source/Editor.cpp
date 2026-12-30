#include <juce_dsp/juce_dsp.h>
#include "Plugin.h"
#include "Presets.h"
#include "OsmiaData.h"
using namespace juce;
using namespace osmia;

namespace
{
const Colour frame (0xff0c1017), black (0xff04060a), cell (0xff121924), edge (0xff283447), cream (0xffeaf2fb), dim (0xff8b9cb4), ink (0xff05070b), hot (0xffff3d7f);
const Colour modeCol[5] = { Colour (0xffffc62e), Colour (0xffff7b3a), Colour (0xff45b4ff), Colour (0xffff4f6b), Colour (0xffc486ff) };
const Colour envCol[6] = { modeCol[0], modeCol[2], Colour (0xff57d6c4), modeCol[4], modeCol[1], Colour (0xffb7d35a) };
constexpr int W = 1280, H = 848;
Font font (float h, bool bold = false)
{
    static const Typeface::Ptr reg = Typeface::createSystemTypefaceFor (OsmiaData::OsmiaSansRegular_ttf, OsmiaData::OsmiaSansRegular_ttfSize), fat = Typeface::createSystemTypefaceFor (OsmiaData::OsmiaSansBold_ttf, OsmiaData::OsmiaSansBold_ttfSize);
    return Font (FontOptions (bold ? fat : reg).withHeight (h * 1.24f));
}
const Def& def (int p) { return defs()[(size_t) p]; }

// Drehregler: dunkler Koerper, Leuchtsegmente rundherum, leuchtender Zeiger. z = Nullpunkt, live = modulierter Momentwert oder -1
void dial (Graphics& g, Point<float> c, float r, float a0, float a1, float z, float pos, Colour col, bool big, bool focus, float live = -1)
{
    const float an = a0 + pos * (a1 - a0), ro = r + (big ? 5.5f : 4.5f); const int n = big ? 41 : 25;
    { Path t; t.addCentredArc (c.x, c.y, ro, ro, 0, jmin (z, an), jmax (z, an), true); g.setColour (col.withAlpha (0.2f)); g.strokePath (t, PathStrokeType (big ? 9.0f : 7.0f)); }
    for (int i = 0; i < n; ++i)
    {
        const float a = a0 + (a1 - a0) * (float) i / (float) (n - 1); const bool on = a >= jmin (z, an) - 0.03f && a <= jmax (z, an) + 0.03f;
        g.setColour (on ? col : edge.withAlpha (0.8f)); g.drawLine ({ c.getPointOnCircumference (ro - 2, a), c.getPointOnCircumference (ro + (big ? 2.5f : 1.5f), a) }, on ? 2.0f : 1.4f);
    }
    const float b = r - 1.5f; const auto e = Rectangle<float> (2 * b, 2 * b).withCentre (c);
    g.setColour (Colours::black.withAlpha (0.55f)); g.fillEllipse (e.translated (0, 2).expanded (1));
    g.setGradientFill (ColourGradient (Colour (0xff46546a), c.x, e.getY(), Colour (0xff0d121b), c.x, e.getBottom(), false)); g.fillEllipse (e);
    g.setGradientFill (ColourGradient (Colour (0xff253042), c.x - b * 0.5f, c.y - b, Colour (0xff131a26), c.x + b * 0.4f, c.y + b, false)); g.fillEllipse (e.reduced (1.6f));
    if (big) { g.setColour (black.withAlpha (0.5f)); g.drawEllipse (e.reduced (b * 0.36f), 1); g.setGradientFill (ColourGradient (Colour (0xff1a2331), c.x, c.y - b * 0.6f, Colour (0xff2a374b), c.x, c.y + b * 0.6f, false)); g.fillEllipse (e.reduced (b * 0.38f)); }
    const Line<float> l { c.getPointOnCircumference (b * (big ? 0.55f : 0.25f), an), c.getPointOnCircumference (b - 2, an) }; g.setColour (col.withAlpha (0.35f)); g.drawLine (l, 6); g.setColour (col.interpolatedWith (Colours::white, 0.55f)); g.drawLine (l, 2.4f);
    if (live >= 0) { const auto p = Rectangle<float> (6, 6).withCentre (c.getPointOnCircumference (ro, a0 + live * (a1 - a0))); g.setColour (hot.withAlpha (0.35f)); g.fillEllipse (p.expanded (2.5f)); g.setColour (Colours::white); g.fillEllipse (p); }
    if (focus) { g.setColour (cream); g.drawEllipse (Rectangle<float> (2 * r + 15, 2 * r + 15).withCentre (c), 1); }
}
// Weicher Schein: verkleinern, weichzeichnen, wieder darueberlegen
Image bloom (const Image& src, int div, float radius)
{
    auto s = src.rescaled (jmax (1, src.getWidth() / div), jmax (1, src.getHeight() / div), Graphics::mediumResamplingQuality), d = Image (Image::ARGB, s.getWidth(), s.getHeight(), true);
    ImageConvolutionKernel k ((int) radius * 2 + 1); k.createGaussianBlur (radius * 0.5f); k.applyToImage (d, s, s.getBounds()); return d;
}

struct Look : LookAndFeel_V4
{
    Look()
    {
        setDefaultSansSerifTypeface (font (15).getTypefacePtr());
        setColour (TextButton::buttonOnColourId, modeCol[0]); setColour (PopupMenu::backgroundColourId, cell); setColour (PopupMenu::textColourId, cream); setColour (PopupMenu::highlightedBackgroundColourId, modeCol[0]); setColour (PopupMenu::highlightedTextColourId, ink);
        setColour (ComboBox::textColourId, cream); setColour (Label::textWhenEditingColourId, cream);
        setColour (TextEditor::backgroundColourId, cell); setColour (TextEditor::textColourId, cream); setColour (TextEditor::outlineColourId, dim); setColour (TextEditor::focusedOutlineColourId, cream); setColour (CaretComponent::caretColourId, cream);
    }
    Font getLabelFont (Label&) override { return font (15); }
    Font getComboBoxFont (ComboBox&) override { return font (15); }
    Font getPopupMenuFont() override { return font (16); }
    void drawComboBox (Graphics& g, int w, int h, bool, int, int, int, int, ComboBox& b) override
    {
        g.setGradientFill (ColourGradient (cell.brighter (0.08f), 0, 0, cell.darker (0.3f), 0, (float) h, false)); g.fillRoundedRectangle (0, 0, (float) w, (float) h, 3);
        g.setColour (b.hasKeyboardFocus (true) || b.isMouseOver (true) ? cream : edge); g.drawRoundedRectangle (0.5f, 0.5f, (float) w - 1, (float) h - 1, 3, 1);
        Path p; const float x = (float) w - 13, y = (float) h / 2; p.addTriangle (x - 4, y - 2, x + 4, y - 2, x, y + 3); g.setColour (dim); g.fillPath (p);
    }
    void positionComboBoxText (ComboBox& b, Label& l) override { l.setBounds (5, 0, b.getWidth() - 24, b.getHeight()); l.setFont (font (15)); }
    void drawLinearSlider (Graphics& g, int x, int y, int w, int h, float pos, float, float, Slider::SliderStyle, Slider& sl) override
    {
        const auto r = Rectangle<int> (x, y, w, h).toFloat(); const float z = sl.getMinimum() < 0 && sl.getMaximum() > 0 ? r.getX() + (float) sl.valueToProportionOfLength (0) * r.getWidth() : r.getX();
        g.setColour (sl.findColour (Slider::backgroundColourId)); g.fillRect (r); const auto c = sl.findColour (Slider::trackColourId), q = c.withAlpha (1.0f); const auto f = Rectangle<float>::leftTopRightBottom (jmin (z, pos), r.getY(), jmax (pos, z + 2), r.getBottom()); g.setGradientFill (ColourGradient (q.withAlpha (0.10f), 0, r.getY(), q.withAlpha (0.42f), 0, r.getBottom(), false)); g.fillRect (f); g.setColour (q); g.fillRect (f.withTop (r.getBottom() - 2)); g.fillRect (pos - 1, r.getBottom() - 9, 2.0f, 9.0f);
    }
    void drawButtonBackground (Graphics& g, Button& b, const Colour&, bool over, bool down) override
    {
        const auto r = b.getLocalBounds().toFloat().reduced (0.5f); const bool on = b.getToggleState(); const auto ac = b.findColour (TextButton::buttonOnColourId);
        g.setGradientFill (on ? ColourGradient (ac.withAlpha (0.10f), 0, 0, ac.withAlpha (0.38f), 0, r.getBottom(), false) : ColourGradient (cell.brighter (down ? 0.3f : 0.08f), 0, 0, cell.darker (0.3f), 0, r.getBottom(), false)); g.fillRoundedRectangle (r, 3);
        g.setColour (on ? ac : over || b.hasKeyboardFocus (false) ? cream : edge); g.drawRoundedRectangle (r, 3, 1); if (on) g.fillRect (r.getX() + 6, r.getBottom() - 2.5f, r.getWidth() - 12, 2.5f);
    }
    void drawButtonText (Graphics& g, TextButton& b, bool, bool) override { g.setFont (font (15, b.getToggleState())); g.setColour (b.getToggleState() ? Colours::white : cream); g.drawText (b.getButtonText(), b.getLocalBounds(), Justification::centred); }
};

//==============================================================================
// Endlosregler neben dem Display: Name, Wertbalken, Wert. Der helle Punkt zeigt den modulierten Momentwert.
struct Knob : Component
{
    Slider s; std::unique_ptr<AudioProcessorValueTreeState::SliderAttachment> a; String name; Colour col; std::function<float()> live; RangedAudioParameter& par; std::function<String()> text;
    struct KL : LookAndFeel_V4
    {
        void drawRotarySlider (Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, Slider& sl) override
        {
            auto& k = *static_cast<Knob*> (sl.getParentComponent()); const float z = sl.getMinimum() < 0 && sl.getMaximum() > 0 ? a0 + (float) sl.valueToProportionOfLength (0) * (a1 - a0) : k.text && k.text().containsAnyOf ("+-") ? (a0 + a1) / 2 : a0;
            dial (g, Rectangle<int> (x, y, w, h).toFloat().getCentre(), (float) jmin (w, h) / 2 - 8, a0, a1, z, pos, k.col, true, sl.hasKeyboardFocus (true), k.live ? k.live() : -1.0f);
        }
    } kl;
    Knob (OsmiaProcessor& p, int id, String n, Colour c, std::function<float()> lv = {}) : name (n), col (c), live (lv), par (*p.state.getParameter (def (id).id))
    {
        s.setSliderStyle (Slider::RotaryHorizontalVerticalDrag); s.setTextBoxStyle (Slider::NoTextBox, true, 0, 0); s.setLookAndFeel (&kl); s.setTitle (def (id).name); s.setWantsKeyboardFocus (true);
        a = std::make_unique<AudioProcessorValueTreeState::SliderAttachment> (p.state, def (id).id, s); s.setDoubleClickReturnValue (true, def (id).def); s.onValueChange = [this] { repaint(); }; addAndMakeVisible (s);
    }
    ~Knob() override { s.setLookAndFeel (nullptr); }
    void resized() override { const int d = getHeight() < 110 ? 56 : 66; s.setBounds ((getWidth() - d) / 2, getHeight() - d, d, d); }
    void paint (Graphics& g) override
    {
        const int w = getWidth(); g.setColour (cream); g.setFont (font (15, true)); g.drawText (name, 0, 0, w, 20, Justification::centredLeft);
        g.setColour (col); g.setFont (font (17)); g.drawText (text ? text() : par.getCurrentValueAsText(), 0, 25, w, 24, Justification::centredLeft);
        const float v = par.getValue(), z = par.getNormalisableRange().start < 0 && par.getNormalisableRange().end == -par.getNormalisableRange().start ? 0.5f : text && text().containsAnyOf ("+-") ? 0.5f : 0.0f; auto r = Rectangle<float> (0, 22, (float) w, 5);
        g.setColour (edge.withAlpha (0.7f)); g.fillRect (r.withHeight (2).translated (0, 2)); g.setColour (col.withAlpha (0.25f)); g.fillRect (r.withX (jmin (v, z) * (float) w).withWidth (jmax (2.0f, std::abs (v - z) * (float) w)).expanded (0, 2)); g.setColour (col); g.fillRect (r.withX (jmin (v, z) * (float) w).withWidth (jmax (2.0f, std::abs (v - z) * (float) w)));
    }
};

struct Choice : ComboBox
{
    std::unique_ptr<AudioProcessorValueTreeState::ComboBoxAttachment> a;
    Choice (OsmiaProcessor& p, int id) { int i = 1; for (auto& c : def (id).choices) addItem (c, i++); setTitle (def (id).name); a = std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment> (p.state, def (id).id, *this); }
};

// Lange Listen der Modulationsmatrix, in Untermenues sortiert
struct ModChoice : ComboBox
{
    ParameterAttachment a;
    ModChoice (OsmiaProcessor& p, int id, bool dest) : a (*p.state.getParameter (def (id).id), [this] (float v) { setSelectedId (1 + roundToInt (v), dontSendNotification); })
    {
        const auto& c = def (id).choices; auto* m = getRootMenu(); auto item = [&] (PopupMenu& q, int i) { q.addItem (i + 1, String::fromUTF8 (c[(size_t) i].c_str())); }; item (*m, 0); auto sub = [&] (const String& t, int from, int to) { PopupMenu q; for (int i = from; i < to; ++i) item (q, i); m->addSubMenu (t, q); };
        if (dest)
        {
            for (int o = 0; o < kOscs; ++o) sub ("Osc " + String (o + 1), dOsc0 + o * kOscDst, dOsc0 + (o + 1) * kOscDst); sub ("Filter und Former", dCut1, dPitch); item (*m, dPitch); item (*m, dAmp);
            const auto& e = extDst(); for (size_t i = 0; i < e.size();) { size_t k = i; while (k < e.size() && e[k].group == e[i].group) ++k; sub (String::fromUTF8 (e[i].group.c_str()), kDst + (int) i, kDst + (int) k); i = k; }
        }
        else { sub ("LFO", sLfo1, sEnvF1); item (*m, sKomplex); sub (String::fromUTF8 ("H\xc3\xbcllkurven"), sEnvF1, sVel); sub ("Spielhilfen", sVel, sRandom); for (int i : { (int) sBend, (int) sPedal, (int) sExpr, (int) sBreath }) item (*m, i); item (*m, sRandom); item (*m, sRandUni); item (*m, sConst); sub ("Sequencer", sSeq1, sUniPos); item (*m, sUniPos); }
        setTitle (def (id).name); a.sendInitialUpdate(); onChange = [this] { a.setValueAsCompleteGesture ((float) (getSelectedId() - 1)); };
    }
};

// Feld unter der Grafik: ziehen, Mausrad oder Doppelklick zum Eintippen
struct Cell : Component
{
    Slider s; std::unique_ptr<AudioProcessorValueTreeState::SliderAttachment> a; std::unique_ptr<Choice> c; String name;
    Cell (OsmiaProcessor& p, int id, String n, Colour col) : name (n)
    {
        if (def (id).type == 2) { c = std::make_unique<Choice> (p, id); addAndMakeVisible (*c); return; }
        s.setSliderStyle (Slider::LinearBar); s.setTitle (def (id).name); s.setColour (Slider::trackColourId, col.withAlpha (0.45f)); s.setColour (Slider::backgroundColourId, cell); s.setColour (Slider::textBoxTextColourId, cream); s.setColour (Slider::textBoxOutlineColourId, edge);
        a = std::make_unique<AudioProcessorValueTreeState::SliderAttachment> (p.state, def (id).id, s); s.setDoubleClickReturnValue (true, def (id).def); addAndMakeVisible (s);
    }
    void resized() override { auto r = getLocalBounds().withTrimmedBottom (18); if (c) c->setBounds (r); else s.setBounds (r); }
    void paint (Graphics& g) override { g.setColour (dim); g.setFont (font (13)); g.drawText (name, 0, getHeight() - 17, getWidth(), 16, Justification::centred); }
};

// Regler im Bedienfeld. Beim Drehen steht statt des Namens der Wert da.
struct PKnob : Component
{
    Slider s; std::unique_ptr<AudioProcessorValueTreeState::SliderAttachment> a; OsmiaProcessor& pr; String name; bool big; int id = -1; Colour col = cream; std::function<void()> touched; std::function<String()> text;
    struct KL : LookAndFeel_V4
    {
        void drawRotarySlider (Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, Slider& sl) override
        {
            auto& k = *static_cast<PKnob*> (sl.getParentComponent()); const float z = sl.getMinimum() < 0 && sl.getMaximum() > 0 ? a0 + (float) sl.valueToProportionOfLength (0) * (a1 - a0) : k.text && k.text().containsAnyOf ("+-") ? (a0 + a1) / 2 : a0;
            dial (g, Rectangle<int> (x, y, w, h).toFloat().getCentre(), (float) jmin (w, h) / 2 - (k.big ? 8.0f : 6.5f), a0, a1, z, pos, k.col, k.big, sl.hasKeyboardFocus (true));
        }
    } kl;
    PKnob (OsmiaProcessor& p, bool b) : pr (p), big (b)
    {
        s.setSliderStyle (Slider::RotaryHorizontalVerticalDrag); s.setTextBoxStyle (Slider::NoTextBox, true, 0, 0); s.setLookAndFeel (&kl); s.setWantsKeyboardFocus (true); s.addMouseListener (this, true); addAndMakeVisible (s);
        s.onDragStart = [this] { if (touched) touched(); }; s.onValueChange = [this] { repaint(); };
    }
    ~PKnob() override { s.removeMouseListener (this); s.setLookAndFeel (nullptr); }
    void bind (int p, String n, Colour c, std::function<String()> t = {}) { name = n; text = t; if (c != col) { col = c; s.repaint(); } if (p != id) { id = p; a.reset(); a = std::make_unique<AudioProcessorValueTreeState::SliderAttachment> (pr.state, def (p).id, s); s.setDoubleClickReturnValue (true, def (p).def); s.setTitle (def (p).name); } repaint(); }
    void mouseEnter (const MouseEvent&) override { repaint(); } void mouseExit (const MouseEvent&) override { repaint(); }
    void resized() override { const int d = getHeight() - 17; s.setBounds ((getWidth() - d) / 2, 0, d, d); }
    void paint (Graphics& g) override
    { const bool on = s.isMouseOverOrDragging() && id >= 0; g.setColour (on ? col : cream); g.setFont (font (13, on)); g.drawText (on ? (text ? text() : pr.state.getParameter (def (id).id)->getCurrentValueAsText()) : name, 0, getHeight() - 17, getWidth(), 16, Justification::centred, false); }
};

enum Page { pgOsc1, pgOsc2, pgOsc3, pgFilter, pgEnv, pgLfo, pgMatrix, pgFx, pgArp, pgLayer, pgSounds };
String u8 (const char* t) { return String::fromUTF8 (t); }

//==============================================================================
// Die Grafik in der Mitte
struct View : Component
{
    OsmiaProcessor& pr; int page = 0, tab = 0, lfoSel = 0, fxSel = 0, seqLane = -1, hover = -1; bool kxOn = false; bool former = false; std::function<void (int)> pick; float yaw = 0.35f; Image mesh, shine; String meshKey; Point<float> down; float d0 = 0, d1 = 0; int grab = 0;
    dsp::FFT fft { 11 }; std::vector<float> buf = std::vector<float> (4096), spec = std::vector<float> (1024, -90.0f);
    View (OsmiaProcessor& p) : pr (p) { setOpaque (true); }

    float get (int p) const { return pr.state.getRawParameterValue (def (p).id)->load(); }
    RangedAudioParameter& par (int p) const { return *pr.state.getParameter (def (p).id); }
    float norm (int p) const { return par (p).getValue(); }
    void set (int p, float n) { par (p).setValueNotifyingHost (jlimit (0.0f, 1.0f, n)); }
    float macro (int o, int j) const { return pr.live().on ? pr.live().macro[o][j].load() : get (osc (o, oM0 + j)); }
    int mode (int o) const { return (int) get (osc (o, oMode)); }
    Rectangle<float> area() const { return getLocalBounds().toFloat().reduced (22, 18).withTrimmedBottom (14); }

    static void curve (Path& p, Rectangle<float> r, const std::function<float (float)>& fn, int step = 2)
    { const int n = (int) r.getWidth(); for (int i = 0; i <= n; i += step) { const float x = r.getX() + (float) i, y = r.getCentreY() - jlimit (-1.0f, 1.0f, fn (jmin (0.99999f, (float) i / (float) n))) * r.getHeight() / 2; if (i) p.lineTo (x, y); else p.startNewSubPath (x, y); } }
    static void glow (Graphics& g, const Path& p, Colour c, float th = 2) { for (auto [w, a] : { std::pair { 8.0f, 0.07f }, { 4.5f, 0.12f }, { 2.4f, 0.22f } }) { g.setColour (c.withAlpha (a)); g.strokePath (p, PathStrokeType (th * w, PathStrokeType::curved)); } g.setColour (c.interpolatedWith (Colours::white, 0.45f)); g.strokePath (p, PathStrokeType (th, PathStrokeType::curved)); }
    static void area2 (Graphics& g, Path p, Rectangle<float> r, float base, Colour c) { Path f (p); f.lineTo (r.getRight(), base); f.lineTo (r.getX(), base); f.closeSubPath();
        ColourGradient q (c.withAlpha (0.42f), 0, r.getY(), c.withAlpha (base < r.getBottom() - 1 ? 0.42f : 0.03f), 0, r.getBottom(), false); if (base < r.getBottom() - 1) q.addColour (0.5, c.withAlpha (0.03f)); g.setGradientFill (q); g.fillPath (f); glow (g, p, c); }
static void grid (Graphics& g, Rectangle<float> r, int nx, int ny)      // Messgitter mit Skalenstrichen am Rand
    {
        const auto c = Colour (0xff7fb2e8); g.setColour (c.withAlpha (0.08f)); for (int i = 0; i <= nx; ++i) g.fillRect (r.getX() + r.getWidth() * (float) i / (float) nx, r.getY(), 1.0f, r.getHeight()); for (int i = 0; i <= ny; ++i) g.fillRect (r.getX(), r.getY() + r.getHeight() * (float) i / (float) ny, r.getWidth(), 1.0f);
        g.setColour (c.withAlpha (0.35f)); for (int i = 0; i <= nx * 4; ++i) { const float x = r.getX() + r.getWidth() * (float) i / (float) (nx * 4), h = i % 4 ? 3.0f : 6.0f; g.fillRect (x, r.getBottom() - h, 1.0f, h); g.fillRect (x, r.getY(), 1.0f, h); }
    }
    static void hud (Graphics& g, Rectangle<float> r, Colour c)               // Eckwinkel ums Display
    {
        g.setColour (c.withAlpha (0.55f)); const float n = 14; for (int i = 0; i < 4; ++i) { const float x = i & 1 ? r.getRight() : r.getX(), y = i & 2 ? r.getBottom() : r.getY(), sx = i & 1 ? -1.0f : 1.0f, sy = i & 2 ? -1.0f : 1.0f; g.drawLine (x, y, x + sx * n, y, 1.5f); g.drawLine (x, y, x, y + sy * n, 1.5f); }
    }

    // Projektion fuer das 3D-Gitter: u = Phase, z = Position in der Tabelle, h = Auslenkung
    Point<float> proj (Rectangle<float> r, float u, float z, float h) const
    {
        const float x = u - 0.5f, d = z - 0.5f, cs = std::cos (yaw), sn = std::sin (yaw), X = x * cs + d * sn * 0.9f, Z = d * cs - x * sn, s = 1 / (2.0f + 0.7f * Z);
        return { r.getCentreX() + X * s * r.getWidth() * 1.28f, r.getCentreY() + r.getHeight() * (0.09f - Z * 0.62f * s - h * 0.36f * s) };
    }
    void wavetable (Graphics& g, int o, Rectangle<float> r, Colour c)
    {
        const int t = (int) get (osc (o, oTable)); const auto ut = t == Tables::count ? pr.getTable (o) : nullptr; const auto wv = ut ? ut->wave() : Tables::get().wave (t < Tables::count ? t : 0); const float warp = get (osc (o, oWarp)), bril = get (osc (o, oBril)); constexpr int N = 40, M = 120; const float sc = jmin (2.0f, g.getInternalContext().getPhysicalPixelScaleFactor());
        const String key = String (t) + "/" + String (warp, 3) + "/" + String (yaw, 3) + "/" + String (o) + "/" + String (sc) + "/" + String (bril, 3) + "/" + String (ut ? (int) pr.assets.load() : -1) + getLocalBounds().toString();
        if (key != meshKey)
        {
            meshKey = key; mesh = Image (Image::ARGB, roundToInt ((float) getWidth() * sc), roundToInt ((float) getHeight() * sc), true); Graphics m (mesh); m.addTransform (AffineTransform::scale (sc)); constexpr float fl = -1.05f;
            for (int i = 0; i <= 16; ++i)                                  // Boden
            { const float q = (float) i / 16; m.setColour (Colour (0xff4d8fd6).withAlpha (0.16f)); m.drawLine ({ proj (r, q, 0, fl), proj (r, q, 1, fl) }, 0.8f); m.drawLine ({ proj (r, 0, q, fl), proj (r, 1, q, fl) }, 0.8f); }
            std::vector<Point<float>> prev, cur ((size_t) M + 1);
            for (int i = N; i >= 0; --i)                                   // von hinten nach vorn, vordere Wellen verdecken hintere
            {
                const float z = (float) i / N; Path p;
                for (int k = 0; k <= M; ++k) { cur[(size_t) k] = proj (r, (float) k / M, z, Osc::wt (wv, 4, z, warp, 1, jmin (0.9999f, (float) k / M), bril)); if (k) p.lineTo (cur[(size_t) k]); else p.startNewSubPath (cur[0]); }
                // Farbe folgt der Auslenkung: Taeler blau, Kaemme in der Farbe der Synthese, Spitzen fast weiss
                const float near = 1 - z, yh = proj (r, 0.5f, z, 1).y, yl = proj (r, 0.5f, z, -1).y, al = 0.42f + 0.58f * near;
                auto heat = [&] (float am) { ColourGradient q (c.interpolatedWith (Colours::white, 0.65f).withAlpha (am), 0, yh, Colour (0xff2f6dff).withAlpha (am), 0, yl, false); q.addColour (0.32, c.withAlpha (am)); q.addColour (0.68, c.interpolatedWith (Colour (0xffb0309a), 0.65f).withAlpha (am)); return q; };
                if (! prev.empty())
                {
                    Path f (p); for (int k = M; k >= 0; --k) f.lineTo (prev[(size_t) k]); f.closeSubPath(); m.setColour (black.withAlpha (0.8f)); m.fillPath (f); m.setGradientFill (heat (0.10f + 0.20f * near)); m.fillPath (f);
                    m.setGradientFill (heat (al * 0.55f)); for (int k = 0; k <= M; k += 5) m.drawLine ({ cur[(size_t) k], prev[(size_t) k] }, 0.8f);
                }
                m.setGradientFill (heat (al)); m.strokePath (p, PathStrokeType (1.2f)); prev = cur;
            }
            shine = bloom (mesh, 4, 9);
        }
        g.drawImage (mesh, getLocalBounds().toFloat()); g.setOpacity (0.8f); g.drawImage (shine, getLocalBounds().toFloat()); g.setOpacity (1);
        const float pos = macro (o, 0), spc = std::exp2 ((macro (o, 1) - 0.5f) * 5); Path p, w; float y0 = 1e9f;       // aktuelle Welle samt Vorhang bis zum Boden
        for (int k = 0; k <= 240; ++k) { auto q = proj (r, (float) k / 240, pos, Osc::wt (wv, 2, pos, warp, spc, jmin (0.9999f, (float) k / 240), bril)); y0 = jmin (y0, q.y); if (k) p.lineTo (q); else p.startNewSubPath (q); }
        const auto b0 = proj (r, 0, pos, -1.05f), b1 = proj (r, 1, pos, -1.05f); w = p; w.lineTo (b1); w.lineTo (b0); w.closeSubPath(); g.setGradientFill (ColourGradient (hot.withAlpha (0.38f), 0, y0, hot.withAlpha (0.0f), 0, jmax (b0.y, b1.y), false)); g.fillPath (w);
        glow (g, p, hot, 2.2f);
        g.setColour (cream); g.setFont (font (17)); g.drawText (ut ? String (ut->name) : t == Tables::count ? String ("Keine eigene Wavetable geladen") : String (def (osc (o, oTable)).choices[(size_t) t]), r.withHeight (22), Justification::centred);
    }
    // Verschaltung: Traeger unten am Ausgang, Modulatoren darueber
    static void algorithm (Graphics& g, const KPatch& K, Rectangle<float> r, Colour c, int sel = -1)
    {
        auto on = [&] (int k) { return K[(size_t) kern (k, kOn)] > 0.5f; }; auto src = [&] (int k, int j) { const int q = (int) K[(size_t) kern (k, kSrc1 + j)] - 1; return q >= 0 && on (q) ? q : -1; };
        int lvl[kKern] = {}; for (int it = 0; it < kKern; ++it) for (int k = 0; k < kKern; ++k) if (on (k)) for (int j = 0; j < 3; ++j) if (const int q = src (k, j); q >= 0 && q != k) lvl[q] = jmin (5, jmax (lvl[q], lvl[k] + 1));
        int top = 0; for (int k = 0; k < kKern; ++k) if (on (k)) top = jmax (top, lvl[k]);
        const float w = r.getWidth() / kKern, h = jmin (44.0f, (r.getHeight() - 14) / (float) (top + 1)), bh = jmin (24.0f, h * 0.68f); auto at = [&] (int k) { return Point<float> (r.getX() + ((float) k + 0.5f) * w, r.getBottom() - 14 - ((float) lvl[k] + 0.5f) * h); };
        g.setColour (dim); g.fillRect (r.getX(), r.getBottom() - 8, r.getWidth(), 1.5f);
        for (int k = 0; k < kKern; ++k) if (on (k))
        {
            const auto p = at (k); if (K[(size_t) kern (k, kOut)] > 0.5f) { g.setColour (cream); g.drawLine (p.x, p.y, p.x, r.getBottom() - 8, 1.6f); }
            for (int j = 0; j < 3; ++j) if (const int q = src (k, j); q >= 0) { const auto a = at (q); if (q == k || lvl[q] <= lvl[k]) { Path l; l.startNewSubPath (a.x, a.y - bh / 2); l.cubicTo (a.x + 4, a.y - bh, p.x + w * 0.45f, p.y - bh, p.x + w * 0.3f, p.y); g.setColour (c.withAlpha (0.6f)); g.strokePath (l, PathStrokeType (1.4f)); } else { g.setColour (c); g.drawArrow ({ a.x, a.y + bh / 2, p.x, p.y - bh / 2 }, 1.4f, 6, 6); } }
            if (K[(size_t) kern (k, kFb)] > 0.001f) { g.setColour (c); g.drawEllipse (p.x + w * 0.24f, p.y - bh * 0.75f, 11, 11, 1.3f); }
        }
        for (int k = 0; k < kKern; ++k) if (on (k) || k == sel) { const auto b = Rectangle<float> (jmin (46.0f, w * 0.7f), bh).withCentre (at (k)); g.setColour (k == sel ? cream : cell.brighter (0.1f)); g.fillRoundedRectangle (b, 4); g.setColour (c.withAlpha (on (k) ? 1.0f : 0.4f)); g.drawRoundedRectangle (b, 4, 1.4f); g.setColour (k == sel ? black : cream); g.setFont (font (14, true)); g.drawText ("K" + String (k + 1), b, Justification::centred); }
    }
    void kernel (Graphics& g, int o, Rectangle<float> r, Colour c)
    {
        const auto K = pr.getPatch (o); float m[kMacros]; for (int j = 0; j < kMacros; ++j) m[j] = macro (o, j);
        static Kernels sim; Rng rn; sim.start (rn); constexpr int N = 1024; const float hz = 130.8128f, sr = hz * 256; std::array<float, N> w {}, w2 {}; sim.render (w.data(), w2.data(), N, K.data(), m, hz, sr, 1, 0, 0, 60, 1, true, true, rn); w.fill (0); w2.fill (0); sim.render (w.data(), w2.data(), N, K.data(), m, hz, sr, 1, 0, 0, 60, 1, true, true, rn);
        float pk = 0.05f; for (auto& x : w) pk = jmax (pk, std::abs (x));
        auto al = r.removeFromLeft (r.getWidth() * 0.32f), a = r.removeFromLeft (r.getWidth() * 0.55f).withTrimmedLeft (24), b = r.withTrimmedLeft (24); algorithm (g, K, al.withTrimmedTop (22), c); grid (g, a, 8, 4); Path p; curve (p, a, [&] (float x) { return 0.9f * w[(size_t) (x * (N - 1))] / pk; }, 1); area2 (g, p, a, a.getCentreY(), c);
        dsp::FFT f (10); std::vector<float> d (2 * N); for (size_t i = 0; i < N; ++i) d[i] = w[i] / pk * (0.5f - 0.5f * std::cos (kTwoPi * (float) i / N)); f.performFrequencyOnlyForwardTransform (d.data(), true);
        grid (g, b, 8, 4); g.setColour (c); for (int k = 1; k < 256; ++k) { const float h = jlimit (0.0f, 1.0f, 1 + Decibels::gainToDecibels (d[(size_t) k] / 256, -60.0f) / 60) * b.getHeight(); g.fillRect (b.getX() + b.getWidth() * (float) k / 256, b.getBottom() - h, jmax (1.0f, b.getWidth() / 256), h); }
        g.setColour (dim); g.setFont (font (14)); g.drawText ("Verschaltung", al.withHeight (20), Justification::topLeft); g.drawText ("Welle", a.withHeight (20), Justification::topRight); g.drawText ("Spektrum", b.withHeight (20), Justification::topRight);
    }
    void particle (Graphics& g, int o, Rectangle<float> r, Colour c)
    {
        auto lanes = r.removeFromTop (r.getHeight() * 0.42f), w = r.withTrimmedTop (12); auto& L = pr.live(); const auto set = pr.getSet (o); const auto& zn = set->z[(size_t) jlimit (0, (int) set->z.size() - 1, L.on ? (int) L.zone[o].load() : 0)]; const auto s = zn.s; const size_t N = s->data.size(); const int sm = (int) get (osc (o, oSmpM));
        const float pos = macro (o, 0), j = 0.004f + 0.25f * get (osc (o, oWarp)) * get (osc (o, oWarp)); auto X = [&] (float v) { return w.getX() + jlimit (0.0f, 1.0f, v) * w.getWidth(); };
        g.setColour (c.withAlpha (sm ? 0.0f : 0.13f)); g.fillRect (Rectangle<float>::leftTopRightBottom (X (pos - j), lanes.getY(), X (pos + j), w.getBottom()));
        const float len = 0.012f * std::pow (250.0f / 12, macro (o, 2)) * (float) s->rate / (float) N * w.getWidth();
        for (int i = 0; i < 8; ++i) { const float y = lanes.getY() + lanes.getHeight() * ((float) i + 0.5f) / 8; g.setColour (cream.withAlpha (0.08f)); g.fillRect (w.getX(), y, w.getWidth(), 1.0f);
            for (int k : { i, i + 8 }) if (const float a = L.on && ! sm ? L.size[o][k].load() : 0.0f; a > 0.01f) { const float hw = jmax (7.0f, len / 2), h = 5.5f, x = X (L.grain[o][k]); Path q; q.startNewSubPath (x - hw, y); q.lineTo (x - hw + 5, y - h); q.lineTo (x + hw - 5, y - h); q.lineTo (x + hw, y); q.lineTo (x + hw - 5, y + h); q.lineTo (x - hw + 5, y + h); q.closeSubPath(); g.setColour ((k < 8 ? modeCol[1] : modeCol[0]).withAlpha (0.25f + 0.75f * a)); g.fillPath (q); } }
        const int n = (int) w.getWidth(); Path p; std::vector<float> pk ((size_t) n), pr_; auto scan = [&] (const std::vector<float>& d, std::vector<float>& out) { out.resize ((size_t) n); for (int i = 0; i < n; ++i) { const size_t f = N * (size_t) i / (size_t) n, e = N * (size_t) (i + 1) / (size_t) n; float m = 0; for (size_t q = f; q < e; q += jmax ((size_t) 1, (e - f) / 40)) m = jmax (m, std::abs (d[q])); out[(size_t) i] = m; } }; scan (s->data, pk); if (s->stereo()) scan (s->right, pr_); else pr_ = pk;      // oben links, unten rechts
        p.startNewSubPath (w.getX(), w.getCentreY()); for (int i = 0; i < n; ++i) p.lineTo (w.getX() + (float) i, w.getCentreY() - pk[(size_t) i] * w.getHeight() * 0.48f); for (int i = n; --i >= 0;) p.lineTo (w.getX() + (float) i, w.getCentreY() + pr_[(size_t) i] * w.getHeight() * 0.48f); p.closeSubPath();
        g.setColour (c.withAlpha (0.8f)); g.fillPath (p); if (sm && L.on) { const float x = X (L.head2[o]); g.setColour (Colours::white.withAlpha (0.25f)); g.fillRect (x - 3, w.getY(), 7.0f, w.getHeight()); g.setColour (Colours::white); g.fillRect (x, w.getY(), 1.5f, w.getHeight()); }
        if (zn.lb > zn.la) { g.setColour (cream.withAlpha (0.5f)); for (double q : { zn.la, zn.lb }) g.fillRect (X ((float) (q / (double) N)), w.getY(), 1.0f, w.getHeight()); }
        g.setColour (hot); g.fillRect (X (pos) - 1, lanes.getY(), 2.5f, w.getBottom() - lanes.getY());
        g.setColour (cream); g.setFont (font (14)); g.drawText (String (s->name), w.translated (0, -19).withHeight (18), Justification::centredLeft); g.drawText (String ((double) N / s->rate, 2) + (s->stereo() ? " s, Stereo" : " s"), w.translated (0, -19).withHeight (18), Justification::centredRight);
    }
    void resonator (Graphics& g, int o, Rectangle<float> r, Colour c)
    {
        grid (g, r, 24, 4); const float tm = macro (o, 0), sp = 2 * macro (o, 3) - 1, base = Osc::stretchBase (sp), sk = get (osc (o, oSkew)), h0 = Osc::cutHz (get (osc (o, oHiC))), hz0 = 261.6f * 261.6f, w = 4 + 16 * (1 - macro (o, 4));      const int cm = (int) get (osc (o, oColM));      // geringe Guete = breite Resonanz
        for (int m = 0; m < 32; ++m)
        {
            const float k = (float) (m + 1), h = jmin (1.0f, Osc::tone (m + 1, tm, cm) * std::pow (1 / (1 + 2 * sk * sk * (k - 1)) / std::sqrt (1 + k * k * hz0 / (h0 * h0)), 0.7f)) * r.getHeight() * 0.94f, x = r.getX() + 14 + (r.getWidth() - 28) * (std::log2 (jmax (0.2f, Osc::partialPos (k, sp, base, (int) get (osc (o, oSprM))))) / 6.3f); if (x > r.getRight()) break;
            Path p; p.startNewSubPath (x - w, r.getBottom()); p.quadraticTo (x - 1.5f, r.getBottom() - h * 0.1f, x, r.getBottom() - h); p.quadraticTo (x + 1.5f, r.getBottom() - h * 0.1f, x + w, r.getBottom()); p.closeSubPath();
            g.setGradientFill (ColourGradient (c.withAlpha (0.75f), 0, r.getBottom() - h, c.withAlpha (0.08f), 0, r.getBottom(), false)); g.fillPath (p); g.setColour (c.withAlpha (0.25f)); g.fillRect (x - 3.5f, r.getBottom() - h, 7.0f, h); g.setColour (m ? c : Colours::white); g.fillRect (x - 1, r.getBottom() - h, 2.2f, h);
        }
    }
    void analyse()
    {
        auto& L = pr.live(); const auto h = L.head.load (std::memory_order_acquire); std::fill (buf.begin(), buf.end(), 0.0f);
        for (uint32 i = 0; i < 2048; ++i) buf[i] = L.scope[(h - 2048 + i) & 4095].load (std::memory_order_relaxed) * (0.5f - 0.5f * std::cos (kTwoPi * (float) i / 2047));
        fft.performFrequencyOnlyForwardTransform (buf.data(), true); for (size_t k = 0; k < 1024; ++k) { const float d = Decibels::gainToDecibels (buf[k] / 512, -90.0f); spec[k] = d > spec[k] ? d : spec[k] + (d - spec[k]) * 0.25f; }
    }
    using Cx = std::complex<float>;
    static Cx resp (float f, int kind, bool steep, float fc, float k, bool raw = false)      // kind: 0 LP, 1 HP, 2 BP, 3 Notch; k = Daempfung
    {
        const Cx s (0, f / fc); auto one = [&] (float k) { const Cx d = s * s + s * k + 1.0f; return kind == 0 ? 1.0f / d : kind == 1 ? s * s / d : kind == 2 ? (raw ? 1.0f : k) * s / d : (s * s + 1.0f) / d; };
        return steep ? one (k) * one (kind == 3 ? k : kSecondK) : one (k);
    }
    static float dB (Cx h) { return Decibels::gainToDecibels (std::abs (h), -90.0f); }
    LinkState link() const { return linkFilters ((int) get (pLink), std::log2 (get (pCut1)), std::log2 (get (pCut2)), resKnob (get (pRes1)), resKnob (get (pRes2))); }
    void formerView (Graphics& g, Rectangle<float> r)
    {
        const int t = (int) get (pDfType); const bool on = pr.live().on; const float a = on ? pr.live().former[0].load() : get (pDfAmt), c = on ? pr.live().former[1].load() : get (pDfCol); const auto col = modeCol[1];
        if (t >= fLp12) { filter (g, r, col, true, a, c); return; }
        grid (g, r, 12, 4); Path p; const char* tx = "";
        if (t == fCombP || t == fCombM) { const float fb = (t == fCombP ? 0.985f : -0.985f) * c; curve (p, r, [&] (float x) { const float f = 20 * std::pow (1000.0f, x), d = 1 / jmax (10.0f, DigiFormer::combFreq (a)); return jlimit (-1.0f, 1.0f, dB (1.0f / (1.0f - fb * std::polar (1.0f, -kTwoPi * f * d))) / 30); }, 1); tx = "Frequenzgang"; }
        else
        {
            const float st = DigiFormer::bitStep (a), n = jmax (3.0f, 160 / std::sqrt (DigiFormer::bitHold (c))); const int md = jmin (5, (int) (c * 5.999f));
            curve (p, r.reduced (0, 10), [&] (float x) { const float s = std::sin (kTwoPi * 2 * x); switch (t) { case fDrive: return 1.2f * driveCurve (md, a, s * 0.5f * kUnit) / kUnit; case fGain: return jlimit (-1.0f, 1.0f, s * 0.2f * DigiFormer::gain (a)); case fBits: { const float z = std::sin (kTwoPi * 2 * std::floor (x * n) / n) * kUnit; return jlimit (-1.0f, 1.0f, 0.8f * (st < 1e-4f ? z : (std::floor (z / st) + 0.5f) * st) / kUnit); } case fRing: return 0.85f * s * (1 - c + c * std::sin (kTwoPi * x * (3 + 60 * a))); default: return 0.6f * s; } }, 1); tx = t == fBypass ? "Bypass: Sinus unver\xc3\xa4ndert" : "Wirkung auf einen Sinus";
            if (t == fDrive) { g.setColour (cream); g.setFont (font (17)); g.drawText (String (driveNames()[(size_t) md]), r.withHeight (22), Justification::centredTop); }
        }
        area2 (g, p, r, r.getCentreY(), t ? col : dim); g.setColour (dim); g.setFont (font (14)); g.drawText (String::fromUTF8 (tx), r.withHeight (18), Justification::topRight);
    }
    void filter (Graphics& g, Rectangle<float> r, Colour c, bool df = false, float dfA = 0, float dfC = 0)
    {
        auto X = [&] (float f) { return r.getX() + r.getWidth() * std::log10 (f / 20) / 3; }; auto Y = [&] (float db) { return r.getY() + r.getHeight() * jlimit (0.0f, 1.0f, (30 - db) / 66); };
        g.setFont (font (13));
        for (int d = 1; d < 5; ++d) for (int m = 1; m < 10; ++m) { const float f = (float) m * std::pow (10.0f, (float) d); if (f < 20 || f > 20000) continue; g.setColour (cream.withAlpha (m == 1 ? 0.2f : 0.07f)); g.fillRect (X (f), r.getY(), 1.0f, r.getHeight()); if (m == 1) { g.setColour (dim); g.drawText (f < 1000 ? String ((int) f) + " Hz" : String ((int) f / 1000) + " kHz", Rectangle<float> (X (f) + 4, r.getBottom() - 18, 60, 16), Justification::left); } }
        for (int db = 24; db >= -36; db -= 12) { g.setColour (cream.withAlpha (db == 0 ? 0.25f : 0.08f)); g.fillRect (r.getX(), Y ((float) db), r.getWidth(), 1.0f); g.setColour (dim); g.drawText (String (db) + " dB", Rectangle<float> (r.getX() + 2, Y ((float) db) - 16, 50, 15), Justification::left); }
        analyse(); const float sr = (float) pr.rate(); Path sp; bool first = true;
        for (float x = 0; x <= r.getWidth(); x += 2) { const float b0 = 20 * std::pow (1000.0f, x / r.getWidth()) / sr * 2048, b1 = 20 * std::pow (1000.0f, (x + 2) / r.getWidth()) / sr * 2048; float v; if (b1 - b0 < 1) { const size_t i = jmin ((size_t) 1022, (size_t) b0); v = spec[i] + (b0 - (float) i) * (spec[i + 1] - spec[i]); } else { v = -90; for (size_t i = (size_t) b0; i <= jmin ((size_t) 1023, (size_t) b1); ++i) v = jmax (v, spec[i]); } const float y = jmap (v, -78.0f, -6.0f, r.getBottom(), r.getY() + 40); const float yy = jlimit (r.getY(), r.getBottom(), y); if (first) sp.startNewSubPath (r.getX() + x, yy); else sp.lineTo (r.getX() + x, yy); first = false; }
        g.setColour (modeCol[2]); g.strokePath (sp, PathStrokeType (1.3f));
        auto plot = [&] (std::function<float (float)> fn, Colour q, bool fill) { Path p; for (float x = 0; x <= r.getWidth(); x += 2) { const float y = Y (fn (20 * std::pow (1000.0f, x / r.getWidth()))); if (x > 0) p.lineTo (r.getX() + x, y); else p.startNewSubPath (r.getX(), y); } if (fill) area2 (g, p, r, r.getBottom(), q); else { g.setColour (q.withAlpha (0.55f)); g.strokePath (p, PathStrokeType (1.2f)); } };
        if (df) { const int z = (int) get (pDfType) - fLp12; plot ([&] (float f) { return dB (resp (f, z / 2, z & 1, DigiFormer::freq (dfA), resToK (resKnob (dfC)))); }, c, true); return; }
        const bool on = pr.live().on; const auto ls = link(); float fc[2], rs[2]; for (int k = 0; k < 2; ++k) { fc[k] = on ? pr.live().cut[k].load() : jlimit (kCutMin, kCutMax, std::exp2 (ls.cut[k])); rs[k] = on ? pr.live().res[k].load() : ls.res[k]; }
        const int lk = (int) get (pLink), t1 = (int) get (pType1), t2 = (int) get (pType2); const FilterCoef co[2] = { filterCoef ((int) get (pModel1), fc[0], rs[0], sr), filterCoef ((int) get (pModel2), fc[1], rs[1], sr) };
        auto one = [&] (float f, int t, const FilterCoef& q) { const auto a = resp (f, t / 6, false, q.f2, jmax (0.001f, q.k2), true); return t & 1 ? a * resp (f, t / 6, false, q.f1, q.k1, true) : a; }; auto h1 = [&] (float f) { return one (f, t1, co[0]); }; auto h2 = [&] (float f) { return one (f, t2, co[1]); };
        if (ls.second) { plot ([&] (float f) { return dB (h1 (f)); }, cream, false); plot ([&] (float f) { return dB (h2 (f)); }, modeCol[4], false); }
        plot ([&] (float f) { return dB (ls.second ? h1 (f) + h2 (f) : h1 (f)); }, c, true);
        for (int k = 0; k < (lk >= lIndep ? 2 : 1); ++k) { const float f = get (k ? pCut2 : pCut1); const auto h = Point<float> (X (f), Y (dB (resp (f, 0, false, f, resToK (resKnob (get (k ? pRes2 : pRes1))))))); g.setColour (k ? modeCol[4] : cream); g.drawEllipse (Rectangle<float> (15, 15).withCentre (h), 2); g.setFont (font (13, true)); g.drawText (String (k + 1), Rectangle<float> (h.x + 9, h.y - 18, 20, 15), Justification::left); }
    }
    static float t2x (float t) { return std::pow (jlimit (0.0f, 1.0f, t / 15), 0.35f); }
    static float x2t (float x) { return 15 * std::pow (jlimit (0.0f, 1.0f, x), 1 / 0.35f); }
    std::array<Point<float>, 4> envPts (Rectangle<float> r, int e) const { const int b = env (e, 0); const float u = r.getWidth() * 0.29f, x1 = r.getX() + t2x (get (b)) * u, x2 = x1 + t2x (get (b + 1)) * u, y = r.getBottom() - get (b + 2) * r.getHeight(), x3 = x2 + r.getWidth() * 0.13f; return { Point<float> { x1, r.getY() }, { x2, y }, { x3, y }, { x3 + t2x (get (b + 3)) * u, r.getBottom() } }; }
    void envelope (Graphics& g, Rectangle<float> r)
    {
        grid (g, r, 12, 4);
        for (int q = 1; q <= kEnvs; ++q)
        {
            const int e = (tab + q) % kEnvs; const bool act = q == kEnvs; const auto c = envCol[e]; auto P = envPts (r, e); Path p; p.startNewSubPath (r.getBottomLeft()); p.lineTo (P[0]); p.quadraticTo ({ P[0].x + (P[1].x - P[0].x) * 0.25f, P[1].y }, P[1]); p.lineTo (P[2]); p.quadraticTo ({ P[2].x + (P[3].x - P[2].x) * 0.25f, P[3].y }, P[3]);
            if (! act) { g.setColour (c.withAlpha (0.3f)); g.strokePath (p, PathStrokeType (1.2f)); continue; }
            if (e == 0 && get (pRwOn) > 0.5f)      // Rewind: der Ton laeuft gespiegelt zu seinem Anfang zurueck
            {
                Path m; m.startNewSubPath (r.getBottomLeft()); m.lineTo (P[0]); m.quadraticTo ({ P[0].x + (P[1].x - P[0].x) * 0.25f, P[1].y }, P[1]); m.lineTo (P[2]); const float w = jmax (1.0f, P[2].x - r.getX()), k = jlimit (0.05f, 1.0f, jmin ((r.getRight() - 110 - P[2].x) / w, 1 / get (pRwSpeed)));
                m.applyTransform (AffineTransform (-k, 0, P[2].x * (1 + k), 0, 1, 0)); const auto vc = modeCol[4]; Path mf (m); mf.lineTo (P[2].x, r.getBottom()); mf.closeSubPath(); g.setColour (vc.withAlpha (0.12f + 0.2f * get (pRwMix))); g.fillPath (mf); glow (g, m, vc);
                g.setColour (vc); g.setFont (12); g.drawText ("REWIND", Rectangle<float> (P[2].x, r.getY(), jmax (80.0f, w * k), r.getHeight()), Justification::centred);
            }
            Path f (p); f.closeSubPath(); g.setColour (c.withAlpha (0.22f)); g.fillPath (f); glow (g, p, c); g.setColour (cream); for (int i : { 0, 1, 3 }) g.drawEllipse (Rectangle<float> (15, 15).withCentre (P[(size_t) i]), 2);
        }
        if (pr.live().on) for (int e = 0; e < kEnvs; ++e) { const float h = pr.live().env[e] * r.getHeight(); g.setColour (envCol[e]); g.fillRect (r.getRight() - 106 + (float) e * 18, r.getBottom() - h, 12.0f, h); }
    }
    int lfoSpeed (int l) const { const float a = get (aud (l, aOn)); return a > 1.5f ? aud (l, aRatio) : a > 0.5f ? aud (l, aFreq) : osmia::lfo (l, get (osmia::lfo (l, lSync)) > 0.5f ? lDiv : lRate); }
    void lfo (Graphics& g, Rectangle<float> r)
    {
        for (int l = 0; l < kLfos; ++l)
        {
            auto a = lfoBox (r, l); const bool act = l == lfoSel; const auto c = envCol[l].withMultipliedAlpha (act ? 1.0f : 0.55f); const int sh = (int) get (osmia::lfo (l, 0)); const float am = get (osmia::lfo (l, 2)); g.setColour (act ? cell : cell.darker (0.55f)); g.fillRoundedRectangle (a, 4); if (act) { g.setColour (c); g.drawRoundedRectangle (a, 4, 1.2f); } a = a.reduced (12, 16);
            const float wp = get (osmia::lfo (l, lWarp)); const bool uni = get (osmia::lfo (l, lPol)) > 0.5f;
            auto w = [=] (float q) { static const float v[8] = { .3f, -.6f, .9f, -.1f, .55f, -.85f, .1f, -.35f }; float y; if (sh == 5) { const int k = (int) (q * 8) & 7; y = Lfo::form (5, q * 8 - std::floor (q * 8), wp, v[k], v[(k + 7) & 7]); } else y = Lfo::form (sh, q, wp, 0, 0); return uni ? am * 0.5f * (y + 1) : am * y; };
            Path p; curve (p, a, w); area2 (g, p, a, a.getCentreY(), c); if (pr.live().on && get (aud (l, aOn)) < 0.5f) { const float q = jlimit (0.0f, 0.999f, pr.live().lfo[l].load()); g.setColour (cream); g.fillEllipse (Rectangle<float> (9, 9).withCentre ({ a.getX() + q * a.getWidth(), a.getCentreY() - w (q) * a.getHeight() / 2 })); }
            g.setColour (act ? cream : dim); g.setFont (font (14, act)); g.drawText ("LFO " + String (l + 1), a.translated (0, -14).withHeight (15), Justification::topLeft); g.drawText (par (lfoSpeed (l)).getCurrentValueAsText(), a.translated (0, -14).withHeight (15), Justification::topRight);
        }
    }
    static Rectangle<float> lfoBox (Rectangle<float> r, int l) { const float w = (r.getWidth() - 24) / 3, h = (r.getHeight() - 12) / 2; return { r.getX() + (float) (l % 3) * (w + 12), r.getY() + (float) (l / 3) * (h + 12), w, h }; }
    int fxType() const { return fxSel < 5 ? (int) get (pFx1 + fxSel) : -1; }
    float delayTime (bool right) const { const bool rr = right && get (pDlyLink) < 0.5f; return jmin (8.0f, get (pDlySync) > 0.5f ? divBeats ((int) get (rr ? pDlyDivR : pDlyDivL)) * 60 / pr.tempoNow.load() : get (rr ? pDlyTimeR : pDlyTime)); }
    static float f2x (float f) { return std::log10 (f / 20) / 3; }
    Point<float> eqPt (Rectangle<float> r, int b) const { const int q = pEqLoF + (b == 0 ? 0 : b == 1 ? 2 : b == 2 ? 5 : 8); return { r.getX() + r.getWidth() * f2x (get (q)), r.getCentreY() - get (q + 1) / 24 * r.getHeight() / 2 }; }
    void routing (Graphics& g, Rectangle<float> r)
    {
        static const int W[7][4] = { { 5, 0, 0, 0 }, { 0, 2, 3, 0 }, { 0, 1, 4, 0 }, { 0, 1, 2, 2 }, { 0, 1, 1, 3 }, { 1, 2, 2, 0 }, { 3, 1, 1, 0 } }; const auto* w = W[(int) get (pFxRoute)]; const int lanes = w[3] ? 3 : w[1] ? 2 : 0; int cols = w[0], m = 0; for (int k = 1; k < 4; ++k) m = jmax (m, w[k]); cols += m;
        const float cw = r.getWidth() / (float) (cols + 1), bw = jmin (128.0f, cw - 26), x0 = r.getX() + cw * 0.5f; int at = 0; const auto c = modeCol[2]; auto X = [&] (int k) { return x0 + (float) k * cw + cw * 0.5f; };
        auto wire = [&] (float x1, float y1, float x2, float y2) { Path p; p.startNewSubPath (x1, y1); p.cubicTo ((x1 + x2) / 2, y1, (x1 + x2) / 2, y2, x2, y2); glow (g, p, c, 1.4f); };
        auto box_ = [&] (float x, float y) { const int t = (int) get (pFx1 + at); const auto b = Rectangle<float> (bw, 46).withCentre ({ x, y }); g.setColour (black); g.fillRoundedRectangle (b, 5); g.setColour (t ? c.withAlpha (0.22f) : cell); g.fillRoundedRectangle (b, 5); g.setColour (t ? c : edge); g.drawRoundedRectangle (b, 5, 1.3f); g.setColour (dim); g.setFont (font (12)); g.drawText ("Effekt " + String (at + 1), b.withHeight (20), Justification::centred); g.setColour (t ? Colours::white : dim); g.setFont (font (16, true)); g.drawText (String (fxNames()[(size_t) t]), b.withTrimmedTop (15), Justification::centred); ++at; };
        const float y0 = r.getCentreY(); const float in = r.getX() + 6, out = r.getRight() - 6, split = w[0] ? X (w[0] - 1) : in; if (w[0]) wire (in, y0, lanes ? split : out, y0);
        for (int k = 0; k < lanes; ++k) { const float y = r.getY() + r.getHeight() * ((float) k + 0.5f) / (float) lanes, a = X (w[0]), b = X (w[0] + jmax (0, w[k + 1] - 1)), e = X (w[0] + m - 1); wire (split, y0, a, y); if (e > a) wire (a, y, e, y); wire (e, y, out, y0); (void) b; }
        for (int k = 0; k < w[0]; ++k) box_ (X (k), y0); for (int k = 0; k < lanes; ++k) for (int j = 0; j < w[k + 1]; ++j) box_ (X (w[0] + j), r.getY() + r.getHeight() * ((float) k + 0.5f) / (float) lanes);
        g.setColour (Colours::white); for (float x : { in, out }) g.fillEllipse (Rectangle<float> (9, 9).withCentre ({ x, y0 }));
    }
    void effects (Graphics& g, Rectangle<float> r)
    {
        const int ft = fxType(); if (ft < 0) { routing (g, r); return; } auto& L = pr.live(); const auto fc = modeCol[2]; auto cap = [&] (const String& t) { g.setColour (dim); g.setFont (font (14)); g.drawText (t, r.translated (0, 3).withHeight (18).withTrimmedRight (6), Justification::topRight); };
        auto resp2 = [&] (std::function<Cx (float)> h, Colour c, bool fill) { Path p; curve (p, r, [&] (float x) { return jlimit (-1.0f, 1.0f, dB (h (20 * std::pow (1000.0f, x))) / 24); }, 1); if (fill) area2 (g, p, r, r.getCentreY(), c); else { g.setColour (c.withAlpha (0.55f)); g.strokePath (p, PathStrokeType (1.3f)); } };
        if (ft == fxOff) { grid (g, r, 12, 4); g.setColour (dim); g.setFont (font (18)); g.drawText (u8 ("Leerer Effektplatz: unten einen Typ w\xc3\xa4hlen"), r, Justification::centred); return; }
        if (ft == fxEq)
        {
            grid (g, r, 12, 4); Biq b[4]; for (int k = 0; k < 4; ++k) { const int q = pEqLoF + (k == 0 ? 0 : k == 1 ? 2 : k == 2 ? 5 : 8); b[k].set (k == 0 ? 0 : k == 3 ? 2 : 1, get (q), get (q + 1), k == 1 || k == 2 ? get (q + 2) : 0.707f, 48000); }
            resp2 ([&] (float f) { Cx y (1, 0); const Cx z = std::polar (1.0f, -kTwoPi * jmin (f, 23900.0f) / 48000); for (auto& q : b) y *= (q.b0 + q.b1 * z + q.b2 * z * z) / (1.0f + q.a1 * z + q.a2 * z * z); return y; }, fc, true);
            for (int k = 0; k < 4; ++k) { const auto p = eqPt (r, k); g.setColour (Colours::white); g.drawEllipse (Rectangle<float> (15, 15).withCentre (p), 2); g.setFont (font (13, true)); g.drawText (String (k + 1), Rectangle<float> (p.x + 9, p.y - 18, 20, 15), Justification::left); } cap ("20 Hz bis 20 kHz, +/- 24 dB"); return;
        }
        if (ft == fxPhaser || ft == fxFlanger || ft == fxChorus)
        {
            grid (g, r, 12, 4); for (int c = 1; c >= 0; --c) resp2 ([&] (float f) -> Cx
            {
                if (ft == fxPhaser) { static const int S[5] = { 2, 4, 8, 12, 16 }; float q[kParams]; for (int i : { (int) pPhFreq, (int) pPhDepth, (int) pPhModel }) q[i] = get (i); const int n = S[(int) get (pPhStages)], md = (int) q[pPhModel]; const float fc0 = Effects::phaserHz (q, Effects::wave ((int) get (pPhShape), L.fxph[2] + 0.5f * get (pPhPhase) * (float) c)), a = 0.5f * kPi * get (pPhMix); float ph = 0;
                    if (md == 1) { const float bw = 1447 * std::exp2 (4 * get (pPhQ) - 2), f2 = fc0 * fc0 + 0.25f * bw * bw; ph = -(float) n * std::atan2 (f * bw, f2 - f * f); } else for (int k = 0; k < n; ++k) ph -= 2 * std::atan (f / (md ? fc0 * std::exp2 ((c ? -0.31f : 0.31f) * get (pPhQ) * ((float) k - 0.5f * (float) (n - 1))) : fc0));
                    const Cx h = std::polar (1.0f, ph); return std::cos (a) + std::sin (a) * h / (1.0f - 0.95f * get (pPhFb) * h); }
                if (ft == fxFlanger) { const float d = 0.001f * (get (pFlDelay) + flangerSweep (get (pFlDepth)) * (0.5f + 0.5f * Effects::wave ((int) get (pFlShape), L.fxph[1] + 0.5f * get (pFlPhase) * (float) c))), m = 0.5f * kPi * get (pFlMix); const Cx h = std::polar (1.0f, -kTwoPi * f * d); return std::cos (m) + std::sin (m) * h / (1.0f - get (pFlFb) * h); }
                const int n = 1 + (int) get (pChoStages); const float ch = 0.5f * kPi * get (pChorus), dp = get (pChoDepth); Cx y (std::cos (ch), 0); for (int k = 0; k < n; ++k) y += std::sin (ch) / std::sqrt ((float) n) * std::polar (1.0f, -kTwoPi * f * (get (pChoDelay) * 0.001f + 0.001f * (float) c + 0.0023f * (float) k + 0.021f * dp * dp * dp * std::sin (kTwoPi * (L.fxph[0] + 0.25f * (float) c + 0.5f * (float) k / (float) n)))); return y;
            }, c ? modeCol[1] : fc, c == 0);
            cap (u8 ("Frequenzgang im Moment, blau links, orange rechts")); return;
        }
        if (ft == fxDrive) { grid (g, r, 8, 4); Path p, q; const auto a = r.withSizeKeepingCentre (r.getHeight() * 1.9f, r.getHeight()); auto fn = [&] (float x) { const float m = get (pDrMix); return x * (1 - m) + m * std::pow (10.0f, get (pDrGain) / 20) * driveCurve ((int) get (pDrType), get (pDrAmt), x * 0.36f) / 0.36f * 0.7f; }; curve (p, a, [&] (float x) { return fn (2 * x - 1); }, 1); g.setColour (edge); g.drawLine (a.getX(), a.getBottom(), a.getRight(), a.getY(), 1); glow (g, p, fc); cap ("Kennlinie: Eingang waagerecht, Ausgang senkrecht"); return; }
        if (ft == fxComp)
        {
            const auto a = r.withTrimmedRight (90); grid (g, a, 12, 4); const float th = get (pCoThr), ra = 1 - 1 / get (pCoRatio), in = get (pCoIn), mk = in + get (pCoOut) + (get (pCoAuto) > 0.5f ? -th * ra : 0); auto Y = [&] (float d) { return a.getBottom() - jlimit (0.0f, 1.0f, (d + 60) / 60) * a.getHeight(); };
            Path p; for (int i = 0; i <= 200; ++i) { const float x = -60 + 60 * (float) i / 200, y = x - jmax (0.0f, x + in - th) * ra + mk; if (i) p.lineTo (a.getX() + a.getWidth() * (float) i / 200, Y (y)); else p.startNewSubPath (a.getX(), Y (y)); } g.setColour (edge.brighter (0.2f)); g.drawLine (a.getX(), a.getBottom(), a.getRight(), a.getY(), 1); g.setColour (cream.withAlpha (0.4f)); g.fillRect (a.getX() + a.getWidth() * jlimit (0.0f, 1.0f, (th - in + 60) / 60), a.getY(), 1.0f, a.getHeight()); area2 (g, p, a, a.getBottom(), fc);
            const auto m = r.withLeft (r.getRight() - 40).withWidth (18); g.setColour (cell); g.fillRect (m); g.setColour (hot); g.fillRect (m.withHeight (jlimit (0.0f, 1.0f, -L.comp.load() / 24) * m.getHeight())); g.setColour (dim); g.setFont (font (13)); g.drawText (String (L.comp.load(), 1) + " dB", m.translated (0, m.getHeight() + 1).withHeight (15).expanded (20, 0), Justification::centred); return;
        }
        if (ft == fxTrem) { grid (g, r, 8, 4); for (int c = 1; c >= 0; --c) { Path p; curve (p, r, [&] (float x) { const float q = 1 - get (pTrDepth) * (0.5f - 0.5f * Effects::wave ((int) get (pTrShape), 2 * x + 0.5f * get (pTrPhase) * (float) c)); return -1 + 2 * q * q; }, 1); if (c) { g.setColour (modeCol[1].withAlpha (0.7f)); g.strokePath (p, PathStrokeType (1.4f)); } else area2 (g, p, r, r.getBottom(), fc); } g.setColour (Colours::white); g.fillRect (r.getX() + r.getWidth() * 0.5f * L.fxph[3], r.getY(), 1.5f, r.getHeight()); cap (u8 ("Lautst\xc3\xa4rke, blau links, orange rechts")); return; }
        grid (g, r, 12, 4); auto has = [&] (int t) { for (int k = 0; k < 5; ++k) if ((int) get (pFx1 + k) == t) return 1.0f; return 0.0f; }; const float dt = delayTime (false), span = dt > 1.6f ? 16.0f : 4.0f, pp = get (pDlyPing), dt2 = delayTime (true), fb = get (pDlyFb), dm = std::sin (0.5f * kPi * get (pDlyMix)) * has (fxDelay), rs = get (pRevSize), rm = get (pRevMix) * get (pRevMix) * has (fxReverb), pre = get (pRevPre); auto X = [&] (float t) { return r.getX() + r.getWidth() * t / span; };
        Path p; const float t60 = reverbTime (rs); curve (p, r, [&] (float x) { return -1 + 2 * rm * 0.85f * (x * span < pre ? 0.0f : std::exp (-6.9f * (x * span - pre) / t60)); }); area2 (g, p, r, r.getBottom(), modeCol[2]);
        g.setColour (cream); g.fillRect (X (0), r.getY(), 4.0f, r.getHeight()); float a = dm; int n = 0;
        if (pp > 0.5f) for (float t = dt; t < span && a > 0.01f && n < 240; t += n & 1 ? dt2 : dt, a *= fb, ++n) { const auto c = n & 1 ? modeCol[1] : modeCol[0]; g.setColour (c.withAlpha (0.25f)); g.fillRect (X (t) - 3, r.getBottom() - a * r.getHeight(), 10.0f, a * r.getHeight()); g.setColour (c); g.fillRect (X (t), r.getBottom() - a * r.getHeight(), 4.0f, a * r.getHeight()); }
        else for (int c = 0; c < 2; ++c) { a = dm; const float d = c ? dt2 : dt; for (float t = d; t < span && a > 0.01f && n < 480; t += d, a *= fb, ++n) { const auto col = c ? modeCol[1] : modeCol[0]; const float x = X (t) + (float) c * 5; g.setColour (col.withAlpha (0.25f)); g.fillRect (x - 3, r.getBottom() - a * r.getHeight(), 10.0f, a * r.getHeight()); g.setColour (col); g.fillRect (x, r.getBottom() - a * r.getHeight(), 4.0f, a * r.getHeight()); } }
        g.setColour (dim); g.setFont (font (13)); for (int s = 1; s < 4; ++s) g.drawText (String (s * (int) span / 4) + " s", Rectangle<float> (X ((float) s * span / 4) + 4, r.getBottom() + 1, 40, 15), Justification::left);
        float lx = r.getRight() - 236; for (auto [t, c] : { std::pair<const char*, Colour> { "Direkt", cream }, { "Delay L", modeCol[0] }, { "R", modeCol[1] }, { "Hall", modeCol[2] } }) { g.setColour (c); g.setFont (font (14)); g.drawText (t, Rectangle<float> (lx, r.getY() + 2, 70, 18), Justification::left); lx += t[0] == 'R' ? 26.0f : 62.0f; }
    }
    //--- Step-Sequencer: seqLane -1 Arpeggiator, 0 Noten, 1 Velocity, 2 Gate, ab 3 die Parameterspuren
    int laneOf() const { return seqLane < 3 ? seqLane : qParam + seqLane - 3; }
    void sequencer (Graphics& g, Rectangle<float> r)
    {
        const int n = (int) get (pSeqN), lane = laneOf(), now = (int) pr.live().arpStep.load(), md = (int) get (pArpOn), rec = pr.recStep.load(); const float w = r.getWidth() / (float) n; const auto top_ = r.removeFromTop (18); r.removeFromTop (4); const auto c = lane == qPitch ? modeCol[0] : lane == qVel ? modeCol[1] : lane == qGate ? Colour (0xff57d6c4) : envCol[(lane - qParam) % kEnvs]; grid (g, r, jmax (1, n / 4), lane == qPitch ? 4 : 4);
        const bool mid = lane == qPitch || lane >= qParam; if (mid) { g.setColour (cream.withAlpha (0.3f)); g.fillRect (r.getX(), r.getCentreY(), r.getWidth(), 1.0f); }
        for (int i = 0; i < n; ++i)
        {
            const float x = r.getX() + (float) i * w, v = pr.pget (sq (lane, i)); const bool on = pr.pget (sq (qOn, i)) > 0.5f || lane >= qParam, act = i == now && md >= 2; const auto col = act ? hot : c;
            if (i % 4 == 0) { g.setColour (Colour (0xff7fb2e8).withAlpha (0.05f)); g.fillRect (x, r.getY(), w, r.getHeight()); }
            const auto m = Rectangle<float> (x + 1, top_.getY(), w - 2, top_.getHeight()); g.setColour (i == rec ? hot : pr.pget (sq (qOn, i)) > 0.5f ? modeCol[0].withAlpha (0.35f) : cell); g.fillRoundedRectangle (m, 2); if (w > 16) { g.setColour (cream.withAlpha (pr.pget (sq (qOn, i)) > 0.5f ? 0.9f : 0.35f)); g.setFont (font (12)); g.drawText (String (i + 1), m, Justification::centred); }
            const float al = on ? 1.0f : 0.25f, y = lane == qPitch ? r.getCentreY() - v / 24 * r.getHeight() / 2 : mid ? r.getCentreY() - v * r.getHeight() / 2 : r.getBottom() - v * r.getHeight(), y0 = mid ? r.getCentreY() : r.getBottom(); auto b = Rectangle<float>::leftTopRightBottom (x + 1.5f, jmin (y, y0), x + w - 1.5f, jmax (y, y0));
            g.setGradientFill (ColourGradient (col.withAlpha (0.55f * al), 0, y, col.withAlpha (0.08f * al), 0, y0 + (y0 == y ? 1.0f : 0.0f), false)); g.fillRect (b); g.setColour (col.interpolatedWith (Colours::white, 0.4f).withAlpha (al)); g.fillRect (x + 1.5f, y - (lane == qPitch ? 3.0f : 1.5f), w - 3, lane == qPitch ? 6.0f : 3.0f); if (act) { g.setColour (hot.withAlpha (0.15f)); g.fillRect (x, r.getY(), w, r.getHeight()); }
            if (i == hover || (lane == qPitch && w > 34)) { const String t = lane == qPitch ? (v > 0 ? "+" : "") + String (roundToInt (v)) : String (roundToInt (v * 100)) + " %"; g.setColour (i == hover ? Colours::white : cream.withAlpha (0.6f)); g.setFont (font (13, i == hover)); g.drawText (t, Rectangle<float> (jmax (40.0f, w), 15).withCentre ({ x + w / 2, y + (y < r.getY() + 20 ? 13.0f : -12.0f) }), Justification::centred); }
        }
        if (md != 2 && ! (md == 3 && lane >= qParam)) { g.setColour (cream); g.setFont (font (15)); g.drawText (lane >= qParam ? "Steht still: Modus auf Sequencer oder Param Seq stellen" : "Steht still: Modus auf Sequencer stellen", r.withHeight (22), Justification::centred); }
    }
    void editSeq (Point<float> q, bool start, bool reset)
    {
        const auto full = area(); auto r = full.withTrimmedTop (22); const int n = (int) get (pSeqN), i = (int) std::floor ((q.x - r.getX()) / r.getWidth() * (float) n), lane = laneOf(); if (i < 0 || i >= n) return;
        if (start) { muting = q.y < full.getY() + 20; if (muting) mute = pr.pget (sq (qOn, i)) > 0.5f ? 0.0f : 1.0f; } hover = i; if (muting) { pr.pset (sq (qOn, i), mute); return; }
        const float u = (r.getBottom() - q.y) / r.getHeight(); pr.pset (sq (lane, i), reset ? initPattern()[(size_t) sq (lane, i)] : lane == qPitch ? (float) roundToInt ((2 * u - 1) * 24) : lane >= qParam ? (std::abs (2 * u - 1) < 0.03f ? 0.0f : 2 * u - 1) : u);
    }
    bool muting = false; float mute = 0;

    //--- Komplex-Modulator: oben das Ergebnis, unten die Kurven A und B
    Rectangle<float> kxBox (int c) const { auto r = area(); r = r.removeFromBottom (r.getHeight() * 0.46f); const float w = (r.getWidth() - 20) / 2; return { r.getX() + (float) c * (w + 20), r.getY() + 16, w, r.getHeight() - 16 }; }
    void komplex (Graphics& g, Rectangle<float> r)
    {
        const auto P = pr.getPattern(); std::array<float, kParams> v; for (int i = pKxRate; i <= pKxNB; ++i) v[(size_t) i] = get (i); auto t = r.removeFromTop (r.getHeight() * 0.50f); grid (g, t, 8, 4); const auto c = modeCol[4]; const bool ev = v[pKxMode] > 1.5f; Path p; curve (p, t, [&] (float q) { return v[pKxAmt] * (2 * Komplex::shape (v.data(), P.data(), q) - 1); }, 1); area2 (g, p, t, ev ? t.getBottom() : t.getCentreY(), c);
        if (pr.live().on) { const float q = jlimit (0.0f, 0.9999f, pr.live().komplex.load()), y = v[pKxAmt] * (2 * Komplex::shape (v.data(), P.data(), q) - 1); const Point<float> o { t.getX() + q * t.getWidth(), t.getCentreY() - y * t.getHeight() / 2 }; g.setColour (Colours::white.withAlpha (0.25f)); g.fillRect (o.x, t.getY(), 1.0f, t.getHeight()); g.setColour (Colours::white); g.fillEllipse (Rectangle<float> (9, 9).withCentre (o)); }
        for (int k = 0; k < 2; ++k)
        {
            const auto b = kxBox (k); const int n = (int) v[(size_t) (k ? pKxNB : pKxNA)]; const float w = b.getWidth() / (float) (ev ? n - 1 : n), mix = k ? v[pKxBlend] : 1 - v[pKxBlend]; const auto col = k ? modeCol[2] : modeCol[0]; grid (g, b, n > 16 ? n / 4 : n, 2); g.setColour (col.withAlpha (0.4f + 0.6f * mix)); g.setFont (font (13, true)); g.drawText ((k ? "Kurve B   " : "Kurve A   ") + String (roundToInt (mix * 100)) + " %", b.translated (0, -16).withHeight (15), Justification::centredLeft);
            Path q; curve (q, b, [&] (float x) { return 2 * Komplex::curve (P.data(), k, n, x, ! ev) - 1; }, 1); area2 (g, q, b, b.getBottom(), col.withMultipliedAlpha (0.35f + 0.65f * mix)); for (int i = 0; i < n; ++i) { const Point<float> o { b.getX() + (float) i * w, b.getBottom() - P[(size_t) kx (k, i)] * b.getHeight() }; const bool h = i == hover && k == grab; g.setColour (h ? hot : Colours::white); g.fillEllipse (Rectangle<float> (h ? 10.0f : 7.0f, h ? 10.0f : 7.0f).withCentre (o)); }
        }
    }
    void editKx (const MouseEvent& e, bool start)
    {
        if (start) { grab = -1; for (int k = 0; k < 2; ++k) if (kxBox (k).expanded (8, 12).contains (e.position)) grab = k; if (grab < 0) return; bending = e.mods.isShiftDown() || e.mods.isRightButtonDown() || e.mods.isCommandDown(); }
        if (grab < 0) return; const auto b = kxBox (grab); const int n = (int) get (grab ? pKxNB : pKxNA); const bool ev = get (pKxMode) > 1.5f; const float x = (e.position.x - b.getX()) / b.getWidth() * (float) (ev ? n - 1 : n);
        if (bending) { if (start) { hover = jlimit (0, n - 1, (int) x); d0 = pr.pget (kxb (grab, hover)); if (d0 > 1.5f) d0 = 0; } pr.pset (kxb (grab, hover), jlimit (-1.0f, 1.0f, d0 + (down.y - e.position.y) / 80)); return; }
        if (start && e.getNumberOfClicks() == 2) { hover = jlimit (0, n - 1, (int) x); const int i = kxb (grab, hover); pr.pset (i, pr.pget (i) > 1.5f ? 0.0f : 2.0f); return; }
        if (start && e.getNumberOfClicks() > 1) return; hover = jlimit (0, n - 1, roundToInt (x)); pr.pset (kx (grab, hover), (b.getBottom() - e.position.y) / b.getHeight());
    }
    bool bending = false;

    //--- Layer: Tastaturbereiche beider Layer
    std::function<void (int)> pickLayer; int lgrab = 0; bool voicePage = false;
    // Unisono-Stapel: waagerecht Panorama, senkrecht Verstimmung, Groesse = Verzoegerung
    void stack (Graphics& g, Rectangle<float> r)
    {
        const int n = (int) get (pUni); const auto c = modeCol[4]; const float det = get (pUniDet), pan = get (pUniPan), dl = get (pUniDelay); auto& L = pr.live(); const auto low = r.removeFromBottom (44); r.removeFromBottom (12); grid (g, r, 8, 6); g.setColour (cream.withAlpha (0.18f)); g.fillRect (r.getCentreX(), r.getY(), 1.0f, r.getHeight()); g.fillRect (r.getX(), r.getCentreY(), r.getWidth(), 1.0f);
        g.setColour (dim); g.setFont (font (13)); g.drawText ("links", r.reduced (6, 2), Justification::centredLeft); g.drawText ("rechts", r.reduced (6, 2), Justification::centredRight); g.drawText ("+60 ct", r.reduced (6, 2), Justification::centredTop); g.drawText ("-60 ct", r.reduced (6, 2), Justification::centredBottom);
        Point<float> pt[8]; for (int i = 0; i < n; ++i) pt[i] = { r.getCentreX() + uniPan (i, n) * pan * r.getWidth() * 0.46f, r.getCentreY() - uniCents (uniPos (i, n), det) / 60 * r.getHeight() * 0.42f };
        for (int i = 1; i < n; ++i) { Path p; p.startNewSubPath (pt[0]); p.lineTo (pt[i]); g.setColour (c.withAlpha (0.22f)); g.strokePath (p, PathStrokeType (1.0f)); }
        for (int i = n; --i >= 0;) { const float late = n > 1 ? 0.4f * dl * dl * (float) i / (float) (n - 1) : 0, d = i ? 16.0f : 22.0f; const auto e = Rectangle<float> (d, d).withCentre (pt[i]); g.setColour (c.withAlpha (0.18f)); g.fillEllipse (e.expanded (9)); g.setColour (i ? c : c.interpolatedWith (Colours::white, 0.6f)); g.fillEllipse (e); if (late > 0.001f) { g.setColour (cream.withAlpha (0.5f)); g.drawEllipse (e.expanded (3 + late * 60), 1); g.setFont (font (12)); g.drawText (String (roundToInt (late * 1000)) + " ms", Rectangle<float> (60, 14).withCentre ({ pt[i].x, e.getBottom() + 12 }), Justification::centred); } }
        const float w = low.getWidth() / kVoices; for (int i = 0; i < kVoices; ++i) { const auto b = Rectangle<float> (low.getX() + (float) i * w + 3, low.getY(), w - 6, 24); const float v = L.voice[i]; g.setColour (cell); g.fillRoundedRectangle (b, 3); if (v > 0.001f) { g.setColour (c.withAlpha (0.25f + 0.6f * v)); g.fillRoundedRectangle (b, 3); } g.setColour (v > 0.001f ? c : edge); g.drawRoundedRectangle (b, 3, 1); g.setColour (v > 0.001f ? Colours::white : dim); g.setFont (font (13)); g.drawText (String (i + 1), b, Justification::centred); }
    }
    float lget (int p) const { return pr.main().state.getRawParameterValue (def (p).id)->load(); }
    void lset (int p, float v) { auto& q = *pr.main().state.getParameter (def (p).id); q.setValueNotifyingHost (q.convertTo0to1 (v)); }
    Rectangle<float> layBox (int k) const { auto r = area().withTrimmedTop (34).withTrimmedBottom (22); const float h = (r.getHeight() - 14) / 2, w = r.getWidth() / 128; const bool sp = lget (pLyMode) > 1.5f; const float lo = sp ? lget (k ? pLyLo2 : pLyLo1) : 0, hi = sp ? lget (k ? pLyHi2 : pLyHi1) : 127; return { r.getX() + lo * w, r.getY() + (float) k * (h + 14), jmax (2.0f, (hi - lo + 1) * w), h }; }
    String n16() const { const int n = (int) get (pUni); return n > 1 && get (pVoice) < 0.5f ? String (16 / n) + (16 / n == 1 ? " Note" : " Noten") + u8 (" mit vollem Stapel, dar\xc3\xbc""ber werden Zusatzstimmen geteilt") : String(); }
    void layers (Graphics& g, Rectangle<float> r)
    {
        const int md = (int) lget (pLyMode), n = 128; const auto k0 = r.withTrimmedTop (r.getHeight() - 18); const float w = r.getWidth() / (float) n; auto body = r.withTrimmedTop (34).withTrimmedBottom (22); const Colour col[2] = { modeCol[0], modeCol[2] };
        for (int i = 0; i < n; ++i) { const bool b = MidiMessage::isMidiNoteBlack (i); g.setColour (b ? Colour (0xff0b0f16) : Colour (0xff8391a5)); g.fillRect (r.getX() + (float) i * w, k0.getY(), w - 0.7f, 11.0f); if (i % 12 == 0) { g.setColour (cream.withAlpha (0.10f)); g.fillRect (r.getX() + (float) i * w, body.getY(), 1.0f, body.getHeight()); g.setColour (dim); g.setFont (font (12)); g.drawText (MidiMessage::getMidiNoteName (i, true, true, 3), Rectangle<float> (r.getX() + (float) i * w, k0.getY() + 11, 40, 14), Justification::left); } }
        for (int k = 0; k < 2; ++k)
        {
            const auto b = layBox (k); auto& q = pr.main().layer (k); const bool sel = &q == &pr, on = k == 0 || md > 0; const auto c = on ? col[k] : edge; g.setGradientFill (ColourGradient (c.withAlpha (sel ? 0.45f : 0.22f), 0, b.getY(), c.withAlpha (0.06f), 0, b.getBottom(), false)); g.fillRoundedRectangle (b, 4); g.setColour (sel ? Colours::white : c); g.drawRoundedRectangle (b, 4, sel ? 1.8f : 1.1f);
            const auto t = Rectangle<float> (r.getX() + 12, b.getY() + 6, r.getWidth() - 24, 24); g.setColour (on ? cream : dim); g.setFont (font (18, true)); g.drawText ("Layer " + String (k + 1) + "   " + (on ? q.state.state["preset"].toString() : String ("aus: Mode auf Layered oder Split stellen")), t, k ? Justification::centredRight : Justification::centredLeft);
            if (on) { const int nv = q.voices.load(); g.setFont (font (14)); g.setColour (dim); g.drawText (String (nv) + (nv == 1 ? " Stimme" : " Stimmen") + (sel ? "     wird gerade bearbeitet" : "     anklicken zum Bearbeiten"), t.translated (0, 24), k ? Justification::centredRight : Justification::centredLeft); }
        }
    }
    void editLayer (Point<float> q, bool start)
    {
        if (start) { lgrab = 0; for (int k = 0; k < 2; ++k) { const auto b = layBox (k); if (! b.expanded (6, 0).contains (q)) continue; if (lget (pLyMode) > 1.5f) { if (std::abs (q.x - b.getX()) < 8) lgrab = k ? pLyLo2 : pLyLo1; else if (std::abs (q.x - b.getRight()) < 8) lgrab = k ? pLyHi2 : pLyHi1; } if (! lgrab && (k == 0 || lget (pLyMode) > 0.5f) && pickLayer) pickLayer (k); break; } }
        if (! lgrab) return; const auto r = area(); const bool hi = lgrab == pLyHi1 || lgrab == pLyHi2; const int n = jlimit (0, 127, roundToInt ((q.x - r.getX()) / r.getWidth() * 128) - (hi ? 1 : 0)); lset (lgrab, hi ? jmax (lget (lgrab - 1), (float) n) : jmin (lget (lgrab + 1), (float) n));
    }
    int arpLen() const { const int k = (int) get (pArpPat); return k < Arp::kPat ? (int) std::strlen (Arp::rhythms()[k]) : (int) get (pArpSteps); }
    float arpAcc (int i) const { const int k = (int) get (pArpPat); if (k >= Arp::kPat) return get (pArpS1 + i % 16); const char c = Arp::rhythms()[k][i]; return c == '.' ? 0.0f : (float) (c - '0') / 9; }
    void arpeggio (Graphics& g, Rectangle<float> r)      // 16 Schritte, kuerzere Muster wiederholen sich blass
    {
        const int n = jmax (1, arpLen()), now = (int) pr.live().arpStep.load(); const bool on = get (pArpOn) > 0.5f; const float w = r.getWidth() / 16, sw = get (pArpSwing), gate = get (pArpGate); const auto c = modeCol[0]; grid (g, r, 4, 4);
        for (int i = 0; i < 16; ++i)
        {
            const float a = arpAcc (i % n), shift = (i & 1) ? (2 * sw - 1) * w : 0, len = (i & 1 ? 2 * (1 - sw) : 2 * sw) * w * gate, al = i < n ? 1.0f : 0.3f, h = a * r.getHeight() * 0.94f; const auto b = Rectangle<float> (r.getX() + (float) i * w + shift + 1, r.getBottom() - h, jmax (3.0f, len - 3), h); const auto col = i == now && on ? hot : c;
            g.setColour (Colour (0xff7fb2e8).withAlpha (i % 4 == 0 ? 0.07f : 0.035f)); g.fillRect (r.getX() + (float) i * w + 1, r.getY(), w - 2, r.getHeight());
            if (a > 0.02f) { g.setGradientFill (ColourGradient (col.withAlpha (0.8f * al), 0, b.getY(), col.withAlpha (0.12f * al), 0, r.getBottom(), false)); g.fillRect (b); g.setColour (col.interpolatedWith (Colours::white, 0.4f).withAlpha (al)); g.fillRect (b.withHeight (2.5f)); if (i == now && on) { g.setColour (hot.withAlpha (0.2f)); g.fillRect (b.expanded (4)); } }
            g.setColour (i < n ? dim : edge); g.setFont (font (12)); g.drawText (String (i + 1), Rectangle<float> (r.getX() + (float) i * w, r.getBottom() + 1, w, 14), Justification::centred);
        }
        g.setColour (cream); g.setFont (font (15)); g.drawText (String (pr.tempoNow.load(), 1) + " BPM" + (pr.hostTempo ? " vom Host" : ""), r.translated (0, 4).withTrimmedRight (6).withHeight (18), Justification::topRight);
    }
    void editStep (Point<float> q)
    {
        const auto r = area(); const int i = (int) ((q.x - r.getX()) / r.getWidth() * 16); if (i < 0 || i > 15) return; const float v = jlimit (0.0f, 1.0f, (r.getBottom() - q.y) / r.getHeight() / 0.94f);
        if ((int) get (pArpPat) < Arp::kPat) { float a[16]; const int n = arpLen(); for (int k = 0; k < 16; ++k) a[k] = arpAcc (k % n); for (int k = 0; k < 16; ++k) set (pArpS1 + k, a[k]); set (pArpSteps, par (pArpSteps).convertTo0to1 ((float) n)); set (pArpPat, 1); }      // Rhythmus als Ausgangspunkt uebernehmen
        if (i >= (int) get (pArpSteps)) set (pArpSteps, par (pArpSteps).convertTo0to1 ((float) (i + 1))); set (pArpS1 + i, v < 0.06f ? 0.0f : v);
    }
    void paint (Graphics& g) override
    {
        g.fillAll (black); auto r = area(); String hint; const auto ac = page <= pgOsc3 ? modeCol[mode (page)] : page == pgFilter ? (former ? modeCol[1] : modeCol[0]) : page == pgEnv ? envCol[tab] : page == pgLfo ? (kxOn ? modeCol[4] : envCol[lfoSel]) : page == pgArp ? modeCol[0] : page == pgLayer && voicePage ? modeCol[4] : modeCol[2];
        { const auto q = getLocalBounds().toFloat(); g.setGradientFill (ColourGradient (ac.withAlpha (0.10f), q.getCentreX(), q.getBottom(), ac.withAlpha (0.0f), q.getCentreX() + q.getWidth() * 0.42f, q.getY() + q.getHeight() * 0.2f, true)); g.fillRect (q); hud (g, q.reduced (4, 4), ac); }
        if (page <= pgOsc3)
        {
            const int m = mode (page); const auto c = modeCol[m]; const char* h[] = { "Ziehen: hoch/runter Position, seitlich drehen", "Ziehen: seitlich Shape, hoch/runter Warp", "Ziehen: Position im Sample", "Ziehen: seitlich Spread, hoch/runter Timbre", "Ziehen: seitlich Timbre, hoch/runter Feedback" }; hint = h[m]; if (m == mKernel) { const auto K = pr.getPatch (page); hint = "Ziehen: seitlich " + String (kmacroName (K.data(), 0)) + ", hoch/runter " + String (kmacroName (K.data(), 2)); }
            if (m == mWavetable) wavetable (g, page, r, c); else if (m == mParticle) particle (g, page, r, c); else if (m == mResonator) resonator (g, page, r, c); else if (m == mKernel) kernel (g, page, r, c);
            else
            {
                grid (g, r, 12, 4); const float wp = macro (page, 2), sy = syncRatio (macro (page, 4)), ct = 1 + 7 * macro (page, 1); const int sh = shapeOf (macro (page, 0)); Random rn (3);
                if (sh < 4) for (int u = 7; u >= 0; --u) { if ((float) u >= ct) continue; const float off = (float) u * 0.035f * (0.2f + macro (page, 3)); Path p; curve (p, r.reduced (0, 12), [&] (float q) { return Osc::shape (sh, std::fmod (q * 3 + off, 1.0f) * sy, wp, 3) * (sh == 0 || sh == 3 ? 0.62f : 0.85f); }, 1); if (u) { g.setColour (c.withAlpha (0.3f)); g.strokePath (p, PathStrokeType (1)); } else area2 (g, p, r, r.getCentreY(), c); }
                else { Path p; float e = 0; const float dens = sh == 6 ? 0.012f : 0.002f + 0.06f * wp; curve (p, r.reduced (0, 12), [&] (float) { if (sh < 6) return rn.nextFloat() * 1.7f - 0.85f; if (rn.nextFloat() < dens) e = 1; e *= 0.86f; return e * (rn.nextFloat() * 1.8f - 0.9f); }, 1); area2 (g, p, r, r.getCentreY(), c); }
                g.setColour (cream); g.setFont (font (17)); g.drawText (String (shapeNames()[(size_t) sh]), r.withHeight (22), Justification::centredTop);
            }
            if (get (osc (page, oLevel)) < 0.001f) { g.fillAll (black.withAlpha (0.55f)); g.setColour (cream); g.setFont (font (18)); g.drawText ("Oszillator ist aus: Level aufdrehen", r, Justification::centred); }
        }
        else if (page == pgFilter) { if (former) { formerView (g, r); hint = "Ziehen: seitlich Amount, hoch/runter Color"; } else { filter (g, r, modeCol[0]); hint = "Ziehen: seitlich Cutoff, hoch/runter Resonanz"; } }
        else if (page == pgEnv) { envelope (g, r); hint = "Punkte ziehen"; }
        else if (page == pgLfo && kxOn) { komplex (g, r); hint = u8 ("Punkte ziehen, mit Shift biegen, Doppelklick: Stufe halten"); }
        else if (page == pgLfo) { lfo (g, r); hint = get (aud (lfoSel, aOn)) > 0.5f ? u8 ("Im H\xc3\xb6rbereich genau: Pitch, Cutoff, Level, Pan, Amp, Wavetable-Position, Waveform-Warp") : String::fromUTF8 ("Anklicken: LFO w\xc3\xa4hlen, seitlich ziehen: Speed"); }
        else if (page == pgFx) { effects (g, r); if (fxType() == fxEq) hint = "Punkte ziehen"; }
        else if (page == pgLayer && voicePage) { stack (g, r); hint = n16(); }
        else if (page == pgLayer) { layers (g, r); hint = lget (pLyMode) > 1.5f ? u8 ("R\xc3\xa4nder ziehen: Tastaturbereich") : String(); }
        else if (page == pgArp && seqLane >= 0) { sequencer (g, r); hint = seqLane == 0 ? u8 ("Malen: Tonh\xc3\xb6he, Leiste oben: stumm, Doppelklick: zur\xc3\xbc""ck") : u8 ("Malen: Wert, Leiste oben: stumm, Doppelklick: zur\xc3\xbc""ck"); }
        else if (page == pgArp) { arpeggio (g, r); hint = "In die Schritte malen: eigenes Muster"; }
        g.setColour (dim); g.setFont (font (13)); g.drawText (hint, getLocalBounds().withTrimmedBottom (3).withTrimmedRight (22).removeFromBottom (17), Justification::centredRight);
    }
    //--- Ziehen in der Grafik
    std::pair<int, int> targets() const
    {
        if (page <= pgOsc3) switch (mode (page)) { case mWavetable: return { -2, osc (page, oM0) }; case mParticle: return { osc (page, oM0), -1 }; case mWaveform: return { osc (page, oM0), osc (page, oM2) }; case mResonator: return { osc (page, oM3), osc (page, oM0) }; default: return { osc (page, oM0), osc (page, oM2) }; }
        if (page == pgFilter) return former ? std::pair<int, int> { pDfAmt, pDfCol } : grab ? std::pair<int, int> { pCut2, pRes2 } : std::pair<int, int> { pCut1, pRes1 };
        if (page == pgLfo) return { lfoSpeed (lfoSel), -1 };
        if (page == pgFx && fxType() == fxEq) { const int q = pEqLoF + (grab == 0 ? 0 : grab == 1 ? 2 : grab == 2 ? 5 : 8); return { q, q + 1 }; }
        if (page == pgEnv) return grab == 0 ? std::pair { env (tab, eA), -1 } : grab == 1 ? std::pair { env (tab, eD), env (tab, eS) } : std::pair { env (tab, eR), -1 };
        return { -1, -1 };
    }
    void mouseDown (const MouseEvent& e) override
    {
        down = e.position; grab = 0; if (page == pgLayer) { if (! voicePage) editLayer (down, true); return; } if (page == pgArp) { if (seqLane >= 0) editSeq (down, true, e.getNumberOfClicks() == 2); else editStep (down); return; } if (page == pgLfo && kxOn) { editKx (e, true); return; } if (page == pgFx && fxType() == fxEq) { float best = 1e9f; for (int k = 0; k < 4; ++k) { const float d = eqPt (area(), k).getDistanceFrom (down); if (d < best) { best = d; grab = k; } } } if (page == pgLfo) for (int l = 0; l < kLfos; ++l) if (l != lfoSel && lfoBox (area(), l).contains (down)) { if (pick) pick (l); break; }
        const bool filt = page == pgFilter && ! former; if (filt && get (pLink) >= (float) lIndep) { auto X = [&] (int p) { return area().getX() + area().getWidth() * std::log10 (get (p) / 20) / 3; }; grab = std::abs (X (pCut2) - down.x) < std::abs (X (pCut1) - down.x) ? 1 : 0; }
        if (page == pgEnv) { auto P = envPts (area(), tab); float best = 1e9f; int n = 0; for (int i : { 0, 1, 3 }) { const float d = P[(size_t) i].getDistanceFrom (down); if (d < best) { best = d; grab = n; } ++n; } }
        auto [a, b] = targets(); d0 = a >= 0 ? norm (a) : yaw; d1 = b >= 0 ? norm (b) : 0; if (a >= 0) par (a).beginChangeGesture(); if (b >= 0) par (b).beginChangeGesture();
        if (page <= pgOsc3 && mode (page) == mParticle) { d0 = (down.x - area().getX()) / area().getWidth(); set (a, d0); }
        if (filt) set (a, par (a).convertTo0to1 (jlimit (kCutMin, 19912.2f, 20 * std::pow (1000.0f, (down.x - area().getX()) / area().getWidth()))));
    }
    void mouseDrag (const MouseEvent& e) override
    {
        if (page == pgLayer) { if (! voicePage) editLayer (e.position, false); return; } if (page == pgArp) { if (seqLane >= 0) editSeq (e.position, false, false); else editStep (e.position); return; } if (page == pgLfo && kxOn) { editKx (e, false); return; } if (page == pgFx) { if (fxType() != fxEq) return; const auto r = area(); auto [a, b] = targets(); set (a, par (a).convertTo0to1 (jlimit (def (a).lo, def (a).hi, 20 * std::pow (1000.0f, (e.position.x - r.getX()) / r.getWidth())))); set (b, par (b).convertTo0to1 (jlimit (-18.0f, 18.0f, (r.getCentreY() - e.position.y) / r.getHeight() * 48))); return; }
        const auto r = area(); const float dx = (e.position.x - down.x) / r.getWidth(), dy = (down.y - e.position.y) / r.getHeight(); auto [a, b] = targets();
        if (a == -2) { yaw = jlimit (-0.75f, 0.75f, d0 + dx * 1.6f); repaint(); }
        else if (page == pgFilter && ! former) set (a, par (a).convertTo0to1 (jlimit (kCutMin, 19912.2f, 20 * std::pow (1000.0f, (e.position.x - r.getX()) / r.getWidth()))));
        else if (page == pgEnv) set (a, par (a).convertTo0to1 (jlimit (def (a).lo, def (a).hi, x2t (t2x (par (a).convertFrom0to1 (d0)) + dx / 0.29f))));
        else if (a >= 0) set (a, d0 + dx);
        if (b >= 0) set (b, d1 + dy);
    }
    void mouseUp (const MouseEvent&) override { hover = -1; if (page == pgLayer) return; if (page == pgArp || (page == pgLfo && kxOn)) { pr.kernelEdited(); return; } auto [a, b] = targets(); if (a >= 0) par (a).endChangeGesture(); if (b >= 0) par (b).endChangeGesture(); }
};

struct Speech : Component      // Text eingeben, der als Wavetable gesprochen wird
{
    TextEditor text; TextButton de { "Deutsch" }, en { "English" }, go { "Sprechen" }, no { "Abbrechen" }; bool german = true; String script; std::function<void (String, bool)> done;
    Speech()
    {
        text.setFont (font (20)); text.setIndents (12, 10); text.setTextToShowWhenEmpty (String::fromUTF8 ("Wort oder kurzer Satz"), dim); text.setInputRestrictions (80); text.setComponentID ("speechtext"); addAndMakeVisible (text); text.onTextChange = [this] { look(); }; text.onReturnKey = [this] { go.triggerClick(); }; text.onEscapeKey = [this] { setVisible (false); };
        for (auto* b : { &de, &en }) { b->onClick = [this, b] { german = b == &de; look(); }; addAndMakeVisible (b); } go.setComponentID ("speechgo"); go.onClick = [this] { if (done && text.getText().trim().isNotEmpty()) { done (text.getText(), german); setVisible (false); } }; no.onClick = [this] { setVisible (false); }; addAndMakeVisible (go); addAndMakeVisible (no); look();
    }
    void look() { de.setToggleState (german, dontSendNotification); en.setToggleState (! german, dontSendNotification); double sec = 0; std::string q; script = {}; for (auto& w : speech::words (text.getText().toStdString(), german)) { auto z = german ? speech::german (w) : speech::english (w); for (auto& x : z) { q += x + " "; if (auto it = speech::phones().find (x); it != speech::phones().end()) sec += it->second.ms / 1000; } q += "  "; sec += 0.13; } if (! q.empty()) script = String (q) + "     " + String (sec, 1) + " s"; repaint(); }
    void open() { setVisible (true); toFront (true); text.grabKeyboardFocus(); text.selectAll(); }
    Rectangle<int> box() const { return getLocalBounds().withSizeKeepingCentre (640, 220); }
    void mouseDown (const MouseEvent& e) override { if (! box().contains (e.getPosition())) setVisible (false); }
    void paint (Graphics& g) override { g.fillAll (black.withAlpha (0.72f)); const auto b = box().toFloat(); g.setGradientFill (ColourGradient (Colour (0xff18202d), 0, b.getY(), Colour (0xff0b0f16), 0, b.getBottom(), false)); g.fillRoundedRectangle (b, 6); g.setColour (modeCol[0]); g.drawRoundedRectangle (b, 6, 1.4f); g.setColour (cream); g.setFont (font (18, true)); g.drawText ("Text als Wavetable sprechen", b.reduced (22, 14).withHeight (24), Justification::topLeft); g.setColour (dim); g.setFont (font (14)); g.drawText (script.isEmpty() ? u8 ("Am klarsten auf C3 und mit h\xc3\xb6""chstens zwei Sekunden") : script, b.reduced (22, 0).withTop (b.getY() + 104).withHeight (24), Justification::centredLeft, true); }
    void resized() override { auto b = box().reduced (22, 0); text.setBounds (b.withTop (b.getY() + 50).withHeight (46)); auto l = b.withTop (b.getY() + 150).withHeight (36); de.setBounds (l.removeFromLeft (100)); l.removeFromLeft (8); en.setBounds (l.removeFromLeft (100)); go.setBounds (l.removeFromRight (140)); l.removeFromRight (8); no.setBounds (l.removeFromRight (120)); }
};

// Samples auf der Tastatur: waagerecht Tasten, senkrecht Velocity. Raender und Flaeche ziehen, Punkt unten = Grundton
struct ZoneMap : Component
{
    OsmiaProcessor& pr; int o = 0, sel = 0, part = 0; std::vector<Zone> z; Zone z0; Point<float> down; uint32 seen = 0;
    ZoneMap (OsmiaProcessor& p) : pr (p) { setOpaque (true); }
    void sync (int osc) { if (osc != o) sel = 0; o = osc; z = pr.getSet (o)->z; seen = pr.assets.load(); sel = jlimit (0, jmax (0, (int) z.size() - 1), sel); repaint(); }
    void commit() { auto s = std::make_shared<SampleSet>(); s->z = z; pr.setSet (o, s); pr.kernelEdited(); seen = pr.assets.load(); repaint(); }
    void remove() { if (z.size() < 2) pr.setSet (o, builtInSet()); else { z.erase (z.begin() + sel); auto s = std::make_shared<SampleSet>(); s->z = z; pr.setSet (o, s); } pr.kernelEdited(); sync (o); }
    Rectangle<float> area() const { return getLocalBounds().toFloat().reduced (22, 0).withTrimmedTop (38).withTrimmedBottom (54); }
    float X (float n) const { return area().getX() + n / 128 * area().getWidth(); } float Y (float v) const { return area().getBottom() - v / 127 * area().getHeight(); }
    Rectangle<float> box (const Zone& q) const { return Rectangle<float>::leftTopRightBottom (X ((float) q.lo), Y ((float) q.vhi), X ((float) q.hi + 1), Y ((float) q.vlo - 1)); }
    static String note (int n) { return MidiMessage::getMidiNoteName (n, true, true, 3); }
    void paint (Graphics& g) override
    {
        g.fillAll (black); const auto r = area(); const auto c = modeCol[(int) pr.state.getRawParameterValue (def (osc (o, oMode)).id)->load()]; View::grid (g, r, 0, 4); View::hud (g, getLocalBounds().toFloat().reduced (4), c);
        for (int n = 0; n < 128; ++n) { const bool b = MidiMessage::isMidiNoteBlack (n); g.setColour (b ? Colour (0xff0b0f16) : Colour (0xff8391a5)); g.fillRect (X ((float) n), r.getBottom() + 3, r.getWidth() / 128 - 0.7f, 10.0f); if (n % 12 == 0) { g.setColour (cream.withAlpha (0.10f)); g.fillRect (X ((float) n), r.getY(), 1.0f, r.getHeight()); g.setColour (dim); g.setFont (font (12)); g.drawText (note (n), Rectangle<float> (X ((float) n), r.getBottom() + 13, 40, 14), Justification::left); } }
        const int act = pr.live().on ? (int) pr.live().zone[o].load() : -1;
        for (int k = 0; k <= (int) z.size(); ++k)
        {
            const int i = k == (int) z.size() ? sel : k; if (i >= (int) z.size() || (k == sel && k < (int) z.size())) continue; const auto& q = z[(size_t) i]; const auto b = box (q).reduced (0.8f); const bool on = i == sel;      // die gewaehlte zuletzt, also oben
            g.setGradientFill (ColourGradient (c.withAlpha (on ? 0.5f : 0.22f), 0, b.getY(), c.withAlpha (on ? 0.16f : 0.06f), 0, b.getBottom(), false)); g.fillRoundedRectangle (b, 3); g.setColour (i == act ? hot : on ? Colours::white : c.withAlpha (0.7f)); g.drawRoundedRectangle (b, 3, on || i == act ? 1.6f : 1.0f);
            if (b.getWidth() > 34) { g.setColour (cream); g.setFont (font (13, on)); g.drawText (String (q.s->name), b.reduced (5, 3), Justification::topLeft); }
            const auto d = Rectangle<float> (on ? 11.0f : 6.0f, on ? 11.0f : 6.0f).withCentre ({ X ((float) q.root + 0.5f), r.getBottom() + 8 }); g.setColour (on ? hot : c); g.fillEllipse (d); if (on) { g.setColour (Colours::white); g.drawEllipse (d, 1.2f); }
        }
        if (sel < (int) z.size()) { const auto& q = z[(size_t) sel]; g.setColour (cream); g.setFont (font (15, true)); g.drawText (String (q.s->name), 26, 12, 330, 22, Justification::centredLeft); g.setColour (c); g.setFont (font (15)); g.drawText ("Grundton " + note (q.root) + "     Tasten " + note (q.lo) + " bis " + note (q.hi) + "     Velocity " + String (q.vlo) + " bis " + String (q.vhi) + (q.lb > q.la ? "     mit Schleife" : ""), 360, 12, getWidth() - 386, 22, Justification::centredRight); }
        g.setColour (dim); g.setFont (font (13)); g.drawText (u8 ("R\xc3\xa4nder oder Fl\xc3\xa4""che ziehen, Punkt = Grundton. Dateien lassen sich hierher ziehen."), getLocalBounds().withTrimmedBottom (3).withTrimmedRight (22).removeFromBottom (17), Justification::centredRight);
    }
    void mouseDown (const MouseEvent& e) override
    {
        down = e.position; part = 0; const auto r = area(); if (z.empty()) return;
        if (down.y > r.getBottom()) { if (down.y > r.getBottom() + 26) return; float best = 1e9f; int hit = sel; for (int i = 0; i < (int) z.size(); ++i) { const float d = std::abs (X ((float) z[(size_t) i].root + 0.5f) - down.x) - (i == sel ? 3.0f : 0.0f); if (d < best) { best = d; hit = i; } } if (best < 12) { sel = hit; part = 5; z0 = z[(size_t) sel]; } repaint(); return; }
        if (! box (z[(size_t) sel]).expanded (5).contains (down) || (e.getNumberOfClicks() == 2)) { int hit = -1; for (int k = 1; k <= (int) z.size(); ++k) { const int i = (sel + k) % (int) z.size(); if (box (z[(size_t) i]).contains (down)) { hit = i; break; } } if (hit < 0) return; sel = hit; }
        z0 = z[(size_t) sel]; const auto b = box (z0); part = std::abs (down.x - b.getX()) < 6 ? 1 : std::abs (down.x - b.getRight()) < 6 ? 2 : std::abs (down.y - b.getY()) < 6 ? 3 : std::abs (down.y - b.getBottom()) < 6 ? 4 : 6; repaint();
    }
    void mouseDrag (const MouseEvent& e) override
    {
        if (part == 0 || sel >= (int) z.size()) return; auto& q = z[(size_t) sel]; int dx = roundToInt ((e.position.x - down.x) / area().getWidth() * 128), dy = roundToInt ((down.y - e.position.y) / area().getHeight() * 127); q = z0;
        if (part == 1) q.lo = jlimit (0, q.hi, q.lo + dx); else if (part == 2) q.hi = jlimit (q.lo, 127, q.hi + dx); else if (part == 3) q.vhi = jlimit (q.vlo, 127, q.vhi + dy); else if (part == 4) q.vlo = jlimit (1, q.vhi, q.vlo + dy); else if (part == 5) q.root = jlimit (0, 127, q.root + dx); else { dx = jlimit (-q.lo, 127 - q.hi, dx); q.lo += dx; q.hi += dx; }
        repaint();
    }
    void mouseUp (const MouseEvent&) override { if (part && sel < (int) z.size()) { const auto& q = z[(size_t) sel]; if (q.lo != z0.lo || q.hi != z0.hi || q.vlo != z0.vlo || q.vhi != z0.vhi || q.root != z0.root) commit(); } part = 0; }
    void mouseMove (const MouseEvent& e) override { if (z.empty()) return; const auto b = box (z[(size_t) sel]); const auto p = e.position; const bool in = b.expanded (5).contains (p); setMouseCursor (in && (std::abs (p.x - b.getX()) < 6 || std::abs (p.x - b.getRight()) < 6) ? MouseCursor::LeftRightResizeCursor : in && (std::abs (p.y - b.getY()) < 6 || std::abs (p.y - b.getBottom()) < 6) ? MouseCursor::UpDownResizeCursor : MouseCursor::NormalCursor); }
};

struct Row : Component      // eine Zeile der Modulationsmatrix
{
    ModChoice src, dst, ctl; Cell amt, cam; int n;
    Row (OsmiaProcessor& p, int s) : src (p, pSlot0 + s * 3, false), dst (p, pSlot0 + s * 3 + 1, true), ctl (p, pCtl0 + s * 2, false), amt (p, pSlot0 + s * 3 + 2, "", modeCol[0]), cam (p, pCtl0 + s * 2 + 1, "", modeCol[2]), n (s + 1) { for (auto* c : std::initializer_list<Component*> { &src, &dst, &ctl, &amt, &cam }) addAndMakeVisible (c); }
    void resized() override { const int h = getHeight(); src.setBounds (44, 0, 200, h); dst.setBounds (280, 0, 240, h); amt.setBounds (534, 0, 220, h + 18); ctl.setBounds (774, 0, 180, h); cam.setBounds (964, 0, getWidth() - 964, h + 18); }
    void paint (Graphics& g) override { g.setColour (dim); g.setFont (font (16)); g.drawText (String (n), 0, 0, 34, getHeight(), Justification::centred); const float y = (float) getHeight() / 2; g.drawArrow ({ 250, y, 274, y }, 1.5f, 8, 7); }
};

//==============================================================================
// Klangverwaltung: links Kategorien, in der Mitte die Klaenge, rechts Suche und Speichern
struct Sounds : Component
{
    struct Item { String name, cat; int factory; File file; };      // factory < 0: eigener Klang
    struct Grid : Component
    {
        Sounds& o; int hot = -1; static constexpr int cols = 4, rowH = 29; Grid (Sounds& s) : o (s) { setWantsKeyboardFocus (true); setTitle (u8 ("Kl\xc3\xa4nge")); }
        int at (Point<int> q) const { const int i = q.y / rowH * cols + jlimit (0, cols - 1, q.x * cols / jmax (1, getWidth())); return isPositiveAndBelow (i, (int) o.shown.size()) ? i : -1; }
        Rectangle<int> box (int i) const { const int w = getWidth() / cols; return { (i % cols) * w, i / cols * rowH, w - 6, rowH - 4 }; }
        void mouseMove (const MouseEvent& e) override { const int i = at (e.getPosition()); if (i != hot) { hot = i; repaint(); } }
        void mouseExit (const MouseEvent&) override { hot = -1; repaint(); }
        void mouseUp (const MouseEvent& e) override { if (const int i = at (e.getPosition()); i >= 0 && ! e.mouseWasDraggedSinceMouseDown()) o.load (o.shown[(size_t) i]); }
        bool keyPressed (const KeyPress& k) override { const int d = k == KeyPress::rightKey ? 1 : k == KeyPress::leftKey ? -1 : k == KeyPress::downKey ? cols : k == KeyPress::upKey ? -cols : 0; if (d) o.step (d); return d != 0; }
        void focusGained (FocusChangeType) override { repaint(); } void focusLost (FocusChangeType) override { repaint(); }
        void paint (Graphics& g) override
        {
            for (int i = 0; i < (int) o.shown.size(); ++i)
            {
                const auto r = box (i); if (! g.clipRegionIntersects (r)) continue; const auto& q = o.shown[(size_t) i]; const bool on = o.isCurrent (q);
                g.setColour (on ? cream : i == hot ? edge : cell); g.fillRoundedRectangle (r.toFloat(), 3); if (on && hasKeyboardFocus (false)) { g.setColour (modeCol[0]); g.drawRoundedRectangle (r.toFloat().reduced (1), 3, 2); }
                g.setColour (on ? black : cream); g.setFont (font (15, on)); g.drawText (q.name, r.reduced (9, 0), Justification::centredLeft);
                if (q.factory < 0) { g.setColour (on ? black : modeCol[0]); g.fillEllipse (Rectangle<float> (6, 6).withCentre ({ (float) r.getRight() - 11, (float) r.getCentreY() })); }
            }
            if (o.shown.empty()) { g.setColour (dim); g.setFont (font (16)); g.drawText (o.cat == 1 && o.search.isEmpty() ? u8 ("Noch keine eigenen Kl\xc3\xa4nge. Rechts benennen und speichern.") : u8 ("Kein Klang gefunden."), getLocalBounds().withHeight (60), Justification::centredLeft); }
        }
    };
    OsmiaProcessor& pr; std::vector<Item> all, shown; StringArray cats; int cat = 0; OwnedArray<TextButton> cb; Grid grid { *this }; Viewport vp; TextEditor search, name; ComboBox group; TextButton save { "Speichern" }, bin { "In den Papierkorb" }, folder { "Ordner zeigen" }, take { "Patches importieren" }; String note; std::function<void()> changed, import;

    Sounds (OsmiaProcessor& p) : pr (p)
    {
        cats = { "Alle", "Eigene" }; for (auto& q : presets()) cats.addIfNotAlreadyThere (q.cat); cats.removeString ("Init");
        for (int i = 0; i < cats.size(); ++i) { auto* b = cb.add (new TextButton (cats[i])); b->setComponentID ("cat" + String (i)); b->onClick = [this, i] { cat = i; filter(); vp.setViewPosition (0, 0); }; addAndMakeVisible (b); }
        vp.setViewedComponent (&grid, false); vp.setScrollBarsShown (true, false); vp.setScrollBarThickness (10); vp.getVerticalScrollBar().setColour (ScrollBar::thumbColourId, dim); addAndMakeVisible (vp);
        for (auto* t : { &search, &name }) { t->setFont (font (16)); t->setIndents (8, 6); addAndMakeVisible (t); }
        search.setTitle ("Suche"); search.setTextToShowWhenEmpty ("Suchen", dim); search.onTextChange = [this] { filter(); }; search.onEscapeKey = [this] { search.clear(); filter(); };
        name.setTitle ("Name des Klangs"); name.setComponentID ("soundName"); name.setTextToShowWhenEmpty ("Name", dim); name.setInputRestrictions (32); name.onTextChange = [this] { note = {}; labels(); }; name.onReturnKey = [this] { store(); };
        for (int i = 2; i < cats.size(); ++i) group.addItem (cats[i], i); group.setTitle ("Kategorie"); group.setSelectedId (4, dontSendNotification); addAndMakeVisible (group);
        save.setComponentID ("soundSave"); save.onClick = [this] { store(); }; bin.onClick = [this] { remove(); }; folder.onClick = [] { OsmiaProcessor::presetFolder().createDirectory(); OsmiaProcessor::presetFolder().revealToUser(); };
        take.setComponentID ("soundImport"); take.onClick = [this] { if (import) import(); }; for (auto* b : { &save, &bin, &folder, &take }) addAndMakeVisible (b); scan();
    }
    String current() const { const auto n = pr.state.state.getProperty ("preset").toString(); return n.isEmpty() ? String ("Init") : n; }
    bool own() const { return (bool) pr.state.state.getProperty ("user", false); }
    bool isCurrent (const Item& q) const { return q.name == current() && (q.factory < 0) == own(); }
    void scan()
    {
        all.clear(); int i = 0; for (auto& q : presets()) all.push_back ({ q.name, q.cat, i++, {} });
        std::vector<Item> mine; for (const auto& f : OsmiaProcessor::presetFolder().findChildFiles (File::findFiles, false, "*.osmia")) { XmlDocument d (f); if (const auto x = d.getDocumentElement (true); x != nullptr && x->hasTagName ("OSMIA_PRESET")) mine.push_back ({ x->getStringAttribute ("name", f.getFileNameWithoutExtension()), x->getStringAttribute ("category"), -1, f }); }
        std::sort (mine.begin(), mine.end(), [] (auto& a, auto& b) { return a.name.compareNatural (b.name) < 0; }); all.insert (all.end(), mine.begin(), mine.end()); filter();
    }
    void filter()
    {
        shown.clear(); const auto t = search.getText().trim(); for (auto& q : all) if ((cat == 0 || (cat == 1 ? q.factory < 0 : q.cat == cats[cat])) && (t.isEmpty() || q.name.containsIgnoreCase (t) || q.cat.containsIgnoreCase (t))) shown.push_back (q);
        for (int i = 0; i < cb.size(); ++i) cb[i]->setToggleState (i == cat, dontSendNotification); size(); labels(); repaint();
    }
    void size() { grid.setSize (vp.getWidth() - 14, jmax (vp.getHeight(), ((int) shown.size() + Grid::cols - 1) / Grid::cols * Grid::rowH)); grid.repaint(); }
    void labels()
    {
        const auto n = name.getText().trim(); save.setButtonText (n.isNotEmpty() && OsmiaProcessor::userFile (n).existsAsFile() ? u8 ("\xc3\x9c""berschreiben") : String ("Speichern")); save.setEnabled (n.isNotEmpty()); save.setAlpha (n.isNotEmpty() ? 1.0f : 0.45f);
        bin.setVisible (own()); repaint();
    }
    void load (const Item& q)
    {
        if (q.factory >= 0) pr.loadPreset (q.factory); else if (! pr.loadUser (q.file)) { note = "Datei ist nicht lesbar."; scan(); return; }
        note = {}; sync(); if (changed) changed();
    }
    void sync() { name.setText (own() ? current() : String(), false); if (own()) for (auto& q : all) if (isCurrent (q)) { const int i = cats.indexOf (q.cat); if (i >= 2) group.setSelectedId (i, dontSendNotification); } labels(); grid.repaint(); }
    void step (int d)
    {
        if (shown.empty()) return; const int n = (int) shown.size(); int c = -1; for (int i = 0; i < n; ++i) if (isCurrent (shown[(size_t) i])) c = i;
        const int t = c < 0 ? 0 : std::abs (d) == 1 ? (c + d + n) % n : jlimit (0, n - 1, c + d); load (shown[(size_t) t]); const auto r = grid.box (t); if (r.getY() < vp.getViewPositionY()) vp.setViewPosition (0, r.getY()); else if (r.getBottom() > vp.getViewPositionY() + vp.getViewHeight()) vp.setViewPosition (0, r.getBottom() - vp.getViewHeight());
    }
    void store()
    {
        const auto n = name.getText().trim(); if (n.isEmpty()) return; const bool ok = pr.saveUser (n, group.getText());
        search.setText ({}, false); if (ok) cat = 1; scan(); sync(); note = ok ? String ("Gespeichert.") : u8 ("Speichern nicht m\xc3\xb6glich."); repaint(); if (changed) changed();
    }
    void remove()
    {
        for (auto& q : all) if (q.factory < 0 && isCurrent (q)) { const bool ok = q.file.moveToTrash(); if (ok) pr.state.state.setProperty ("user", false, nullptr); scan(); sync(); note = ok ? String ("Liegt im Papierkorb.") : u8 ("L\xc3\xb6schen nicht m\xc3\xb6glich."); repaint(); if (changed) changed(); return; }
    }
    void resized() override
    {
        auto r = getLocalBounds().reduced (12, 10); auto l = r.removeFromLeft (120); const int h = l.getHeight() / cb.size(); for (auto* b : cb) b->setBounds (l.removeFromTop (h).withTrimmedBottom (3));
        r.removeFromLeft (14); auto q = r.removeFromRight (210); r.removeFromRight (10); vp.setBounds (r);
        search.setBounds (q.removeFromTop (32)); q.removeFromTop (44); name.setBounds (q.removeFromTop (32)); q.removeFromTop (6); group.setBounds (q.removeFromTop (30)); q.removeFromTop (6); save.setBounds (q.removeFromTop (32)); q.removeFromTop (30);
        folder.setBounds (q.removeFromBottom (28)); q.removeFromBottom (6); take.setBounds (q.removeFromBottom (28)); q.removeFromBottom (6); bin.setBounds (q.removeFromBottom (28)); size();
    }
    void paint (Graphics& g) override { g.setColour (dim); g.setFont (font (14, true)); g.drawText ("Eigenen Klang speichern", name.getX(), name.getY() - 24, 210, 20, Justification::left); g.setColour (cream); g.setFont (font (14)); g.drawText (note, save.getX(), save.getBottom() + 4, 210, 22, Justification::left); }
};

//==============================================================================
// Tiefe Bearbeitung eines Kernel-Oszillators: tab 1-6 = Kernel, 7 = Makros
struct KernelPage : Component
{
    // Ein Wert: Name links, Auswahl oder Balken rechts
    struct Item : Component
    {
        KernelPage& o; int idx; String name; Slider s; std::unique_ptr<ComboBox> c; bool labelled;
        Item (KernelPage& k, int i, String n, bool lab = true) : o (k), idx (i), name (n), labelled (lab)
        {
            const auto& d = kdefs()[(size_t) i]; const auto title = (o.tab <= kKern ? "Kernel " + String (o.tab) + " " : "Makro ") + n;
            if (! d.choices.empty())
            {
                c = std::make_unique<ComboBox>(); c->setTitle (title);
                if (i >= kMac0) { auto* m = c->getRootMenu(); m->addItem (1, "-"); for (int q = 0; q < kKern; ++q) { PopupMenu sub; for (int z = 0; z < kKD; ++z) sub.addItem (1 + kdest (q, z), String (d.choices[(size_t) kdest (q, z)])); m->addSubMenu ("Kernel " + String (q + 1), sub); } }
                else { int q = 1; for (auto& t : d.choices) c->addItem (t, q++); }
                c->setSelectedId (1 + (int) o.get (i), dontSendNotification); c->onChange = [this] { o.put (idx, (float) (c->getSelectedId() - 1)); o.changedChoice (idx); }; addAndMakeVisible (*c); return;
            }
            s.setSliderStyle (Slider::LinearBar); s.setTitle (title); s.setRange (d.lo, d.hi, d.step); if (i < kMac0 && i % kKP == kHz) s.setSkewFactorFromMidPoint (500); s.setColour (Slider::trackColourId, modeCol[4].withAlpha (0.45f)); s.setColour (Slider::backgroundColourId, cell); s.setColour (Slider::textBoxTextColourId, cream); s.setColour (Slider::textBoxOutlineColourId, edge);
            const bool lfo = i < kMac0 && i % kKP == kHz && (int) o.get (i - kHz + kPitch) == krLfo; const float def = templatePatch ((int) o.get (kTpl))[(size_t) i];
            s.textFromValueFunction = [this, lfo] (double v) { return lfo ? String (v / 200, 2) + " Hz" : String (ktext (idx, (float) v)); };
            s.valueFromTextFunction = [this, lfo, pct = d.hi <= 1.0f] (const String& t) { const auto z = t.replaceCharacter (',', '.'); double v = z.getDoubleValue(); const int q = idx < kMac0 ? idx % kKP : -1; if (q == kAtt || q == kDec || q == kDec2 || q == kRel) return std::sqrt (jlimit (0.0, 1.0, (z.containsIgnoreCase ("ms") ? v / 1000 : v) / 10)); if (lfo) return v * 200; if (q == kHz && z.containsIgnoreCase ("k")) return v * 1000; return pct ? v / 100 : v; };
            s.setDoubleClickReturnValue (true, def); s.setValue (o.get (i), dontSendNotification); s.updateText(); s.onValueChange = [this] { o.put (idx, (float) s.getValue()); }; s.onDragEnd = [this] { o.pr.kernelEdited(); }; addAndMakeVisible (s);
        }
        void resized() override { auto r = getLocalBounds(); if (labelled) r.removeFromLeft (92); if (c) c->setBounds (r); else s.setBounds (r); }
        void paint (Graphics& g) override { if (! labelled) return; g.setColour (dim); g.setFont (font (14)); g.drawText (name, 0, 0, 88, getHeight(), Justification::centredLeft); }
    };
    OsmiaProcessor& pr; int osci = 0, tab = 1; OwnedArray<Item> items; Rectangle<int> algo, envl; std::function<void()> relabel;
    KernelPage (OsmiaProcessor& p) : pr (p) {}
    float get (int i) const { return pr.kget (osci, i); }
    void put (int i, float v) { pr.kset (osci, i, v); repaint(); }
    void changedChoice (int i)
    {
        if (i >= kMac0) { put (kTpl, 0); if (relabel) relabel(); }                        // eigene Makros: Namen kommen jetzt vom Ziel
        else if (const int q = i % kKP; q == kPitch || q == kType) MessageManager::callAsync ([sp = SafePointer<KernelPage> (this)] { if (sp) sp->build (sp->osci, sp->tab); });
        pr.kernelEdited();
    }
    void add (int idx, String n, Rectangle<int> r, bool lab = true) { auto* q = items.add (new Item (*this, idx, n, lab)); addAndMakeVisible (q); q->setBounds (r); }
    void build (int o, int t)
    {
        items.clear(); osci = o; tab = t; algo = envl = {}; const auto r = getLocalBounds().reduced (14, 6);
        if (t <= kKern)
        {
            const int k = t - 1, w = (r.getWidth() - 3 * 24) / 4, h = jmin (31, (r.getHeight() - 24) / 9); auto cell_ = [&] (int col, int row) { return Rectangle<int> (r.getX() + col * (w + 24), r.getY() + 24 + row * h, w, h - 5); }; int row = 0; auto put_ = [&] (int col, int p, String n = {}) { add (kern (k, p), n.isEmpty() ? String (kdefs()[(size_t) kern (k, p)].name) : n, cell_ (col, row++)); };
            const int type = (int) get (kern (k, kType)), pm = (int) get (kern (k, kPitch));
            put_ (0, kOn); put_ (0, kType); put_ (0, kPitch); if (pm <= krRatioOffs) put_ (0, kRat); else put_ (0, pm == krSemi ? kSemi : kHz); put_ (0, kDet); if (pm == krRatioOffs || pm == krSemi) put_ (0, kOffs); put_ (0, kPhase); if (type == ktTable) put_ (0, kWt); if (type == ktTable || type == ktReso) put_ (0, kWtPos);
            row = 4; algo = cell_ (1, 0).getUnion (cell_ (1, 3)); put_ (1, kSrc1); put_ (1, kSrc2); put_ (1, kSrc3); put_ (1, kMod); put_ (1, kFb);
            row = 3; envl = cell_ (2, 0).getUnion (cell_ (2, 2)); put_ (2, kAtt); put_ (2, kDec); put_ (2, kLev1); put_ (2, kDec2); put_ (2, kSus); put_ (2, kRel);
            row = 0; put_ (3, kOut); put_ (3, kPan); put_ (3, kLev); put_ (3, kScale); put_ (3, kVelo); put_ (3, kLoSplit); put_ (3, kLoBias); put_ (3, kHiSplit); put_ (3, kHiBias);
        }
        else
        {
            const int w = (r.getWidth() - 4 * 18) / kMacros, h = 40; for (int m = 0; m < kMacros; ++m) for (int d = 0; d < kMacDest; ++d) { auto c = Rectangle<int> (r.getX() + m * (w + 18), r.getY() + 34 + d * h, w, 27); add (kmac (m, d, 0), "Regler " + String (m + 1) + " Ziel " + String (d + 1), c.removeFromLeft (w * 56 / 100), false); c.removeFromLeft (6); add (kmac (m, d, 1), "Regler " + String (m + 1) + " Menge " + String (d + 1), c, false); }
        }
        repaint();
    }
    void paint (Graphics& g) override
    {
        g.fillAll (black); const auto r = getLocalBounds().reduced (14, 6); const auto K = pr.getPatch (osci); g.setFont (font (15, true));
        if (tab > kKern) { const int w = (r.getWidth() - 4 * 18) / kMacros; for (int m = 0; m < kMacros; ++m) { g.setColour (modeCol[4]); g.drawText (String (kmacroName (K.data(), m)), r.getX() + m * (w + 18), r.getY(), w, 24, Justification::centredLeft); } return; }
        const int w = (r.getWidth() - 3 * 24) / 4; const char* n[] = { "Welle", "Modulation", "H\xc3\xbcllkurve", "Pegel" }; g.setColour (cream); for (int i = 0; i < 4; ++i) g.drawText (u8 (n[i]), r.getX() + i * (w + 24), r.getY() - 2, w, 22, Justification::centredLeft);
        View::algorithm (g, K, algo.toFloat().reduced (4, 2), modeCol[4], tab - 1);
        // Huellkurve mit verzerrter Zeitachse, damit kurze und lange Zeiten sichtbar bleiben
        const int k = tab - 1; auto e = envl.toFloat().reduced (1, 4); auto v = [&] (int p) { return K[(size_t) kern (k, p)]; }; const float A = 0.04f + v (kAtt), D = 0.04f + v (kDec), D2 = 0.04f + v (kDec2), H = 0.25f, Rl = 0.04f + v (kRel), sum = jmax (2.2f, A + D + D2 + H + Rl); float x = e.getX(); auto X = [&] (float t) { return x += e.getWidth() * t / sum; }; auto Y = [&] (float q) { return e.getBottom() - q * e.getHeight(); };
        Path p; p.startNewSubPath (x, Y (0)); const float x0 = x, x1 = X (A); p.quadraticTo (x0 + (x1 - x0) * 0.3f, Y (0.85f), x1, Y (1)); p.lineTo (X (D), Y (v (kLev1))); p.lineTo (X (D2), Y (v (kSus))); p.lineTo (X (H), Y (v (kSus))); p.lineTo (X (Rl), Y (0)); View::grid (g, e, 6, 2); View::glow (g, p, modeCol[4], 1.8f);
    }
};
} // namespace

//==============================================================================
struct Panel : Component, Timer, FileDragAndDropTarget
{
    OsmiaProcessor& pr; View view; OwnedArray<TextButton> nav, tabs, modes; OwnedArray<Knob> knobs; OwnedArray<Cell> cells; OwnedArray<Row> rows; Sounds sounds; KernelPage kpage; ZoneMap zmap; Speech talk; ComboBox ktpl; int ktab = 0; TextButton preset, store { "Speichern" }, prev { "<" }, next { ">" }, load { "Laden" }, envSelect { "Select" }, routing { "Routing" }, linkB { "Link" };
    OwnedArray<PKnob> pk; PKnob *kOsc[kOscs][7] {}, *kLev[kOscs] {}, *kFil[6] {}, *kEnv[2][6] {}, *kDf[3] {}, *kLfo[3] {}, *kMaster = nullptr;
    std::unique_ptr<FileChooser> fc; File lastDir; uint32 aseen = 0; int form = -1; MidiKeyboardComponent kb; uint32 kseen = 0; int sub = 0, page = -1, back = 0, shown[kOscs] { -1, -1, -1 }, bank = 0, pair = 0; PKnob* lfoPick = nullptr;
    static constexpr int side = 148, top = 50, viewH = 296, py = 458, ph = 322;
    static constexpr int envA[3] = { 1, 2, 4 }, envB[3] = { 0, 3, 5 };       // Paare des Select-Tasters: oben / unten

    OwnedArray<TextButton> lay; std::function<void (int)> switchLayer;
    Panel (OsmiaProcessor& p) : pr (p), view (p), sounds (p), kpage (p), zmap (p), kb (p.main().keys, MidiKeyboardComponent::horizontalKeyboard)
    {
        const char* n[] = { "Osc 1", "Osc 2", "Osc 3", "Filter", "Env", "LFO", "Matrix", "Effekte", "Arp/Seq", "Layer" }; const char* id[] = { "osc1", "osc2", "osc3", "filter", "env", "lfo", "matrix", "fx", "arp", "layer" };
        for (int i = 0; i < 10; ++i) { auto* b = nav.add (new TextButton (n[i])); b->setComponentID (id[i]); b->onClick = [this, i] { if (i == pgFilter && page == pgFilter) view.former = ! view.former; setPage (i); }; addAndMakeVisible (b); b->setBounds (172 + i * 96, 9, 91, 32); }
        preset.setTitle (u8 ("Kl\xc3\xa4nge \xc3\xb6""ffnen")); preset.setComponentID ("sounds"); preset.onClick = [this] { if (page == pgSounds) setPage (back); else { back = page; sounds.scan(); sounds.sync(); setPage (pgSounds); } };
        store.onClick = [this] { if (page != pgSounds) preset.onClick(); sounds.name.grabKeyboardFocus(); }; sounds.changed = [this] { timerCallback(); }; sounds.import = [this] { askPatches(); };
        prev.setTitle ("Vorheriges Preset"); next.setTitle (String::fromUTF8 ("N\xc3\xa4""chstes Preset")); prev.onClick = [this] { sounds.step (-1); }; next.onClick = [this] { sounds.step (1); };
        load.setComponentID ("load"); load.onClick = [this]
        {
            if (page > pgOsc3) return; const int m = view.mode (page); if (m == mParticle || m == mResonator) { askSamples (false); return; }
            PopupMenu q; q.addItem ("Wavetable oder Einzelwelle laden", [this] { askTable (false); }); q.addItem ("Aufnahme analysieren", [this] { askTable (true); }); q.addItem ("Text sprechen", [this] { talk.open(); }); q.showMenuAsync (PopupMenu::Options().withTargetComponent (load));
        };
        addChildComponent (zmap); talk.setBounds (0, 0, W, H); talk.done = [this] (String t, bool g) { if (page > pgOsc3) return; tell (pr.importSpeech (page, t, g)); setPage (page); }; addChildComponent (talk);
        for (int k = 0; k < 2; ++k) { auto* b = lay.add (new TextButton (String (k + 1))); b->setTitle ("Layer " + String (k + 1) + " bearbeiten"); b->setComponentID ("layer" + String (k + 1)); b->setColour (TextButton::buttonOnColourId, k ? modeCol[2] : modeCol[0]); b->setToggleState (&pr == &pr.main().layer (k), dontSendNotification); b->setBounds (1098 + k * 34, 411, 30, 32); b->onClick = [this, k] { if (switchLayer) switchLayer (k); }; addChildComponent (b); }
        view.pickLayer = [this] (int k) { if (&pr != &pr.main().layer (k) && switchLayer) switchLayer (k); };
        view.pick = [this] (int l) { pickLfo (l); };
        for (auto* c : std::initializer_list<Component*> { &preset, &store, &prev, &next, &load, &view, &kb }) addAndMakeVisible (c); addChildComponent (sounds); sounds.setBounds (16, top, W - 32, viewH + 57);
        kb.setAvailableRange (24, 108); kb.setKeyWidth ((float) (W - 32) / 50.0f); kb.setScrollButtonsVisible (false); kb.setColour (MidiKeyboardComponent::whiteNoteColourId, Colour (0xffc3cfde)); kb.setColour (MidiKeyboardComponent::blackNoteColourId, Colour (0xff0b0f16)); kb.setColour (MidiKeyboardComponent::keyDownOverlayColourId, modeCol[0].withAlpha (0.9f));
        addChildComponent (kpage); kpage.setBounds (18, top + 40, W - 36, viewH + 16); kpage.relabel = [this] { bindOsc (page); };
        ktpl.setTitle ("Kernel-Vorlage"); { int i = 1; for (auto& t : ktemplates()) ktpl.addItem (t.name, i++); } ktpl.onChange = [this] { if (page <= pgOsc3 && ktpl.getSelectedId() > 0) setTemplate (page, ktpl.getSelectedId() - 1); }; addChildComponent (ktpl);
        setSize (W, H); load.setBounds (W - 144, 9, 128, 32); prev.setBounds (276, 411, 34, 32); preset.setBounds (316, 411, 330, 32); next.setBounds (652, 411, 34, 32); store.setBounds (698, 411, 110, 32); kb.setBounds (16, 788, W - 32, 50);
        buildPanel(); setPage (0); timerCallback(); startTimerHz (30);
    }

    //--- Eigenes Material
    static String kinds() { return "*.wav;*.aif;*.aiff;*.flac;*.mp3;*.ogg"; }
    void tell (const String& t) { if (t.isNotEmpty()) AlertWindow::showMessageBoxAsync (MessageBoxIconType::WarningIcon, "Osmia", t); }
    void ask (const String& title, bool many, std::function<void (const Array<File>&)> f)
    {
        fc = std::make_unique<FileChooser> (title, lastDir.isDirectory() ? lastDir : File::getSpecialLocation (File::userMusicDirectory), kinds());
        fc->launchAsync (FileBrowserComponent::openMode | FileBrowserComponent::canSelectFiles | (many ? FileBrowserComponent::canSelectMultipleItems : 0), [sp = SafePointer<Panel> (this), f] (const FileChooser& c) { if (sp == nullptr) return; Array<File> q; for (auto& x : c.getResults()) if (x.existsAsFile()) q.add (x); if (! q.isEmpty()) { sp->lastDir = q[0].getParentDirectory(); f (q); } });
    }
    void askSamples (bool add) { ask (add ? u8 ("Samples hinzuf\xc3\xbcgen") : String ("Samples laden"), true, [this, o = page, add] (const Array<File>& q) { takeSamples (o, q, add); }); }
    void askTable (bool analyse) { ask (analyse ? "Aufnahme analysieren" : "Wavetable laden", false, [this, o = page, analyse] (const Array<File>& q) { tell (pr.importTable (o, q[0], analyse)); setPage (page); }); }
    void takeSamples (int o, const Array<File>& q, bool add)
    {
        const auto before = pr.getSet (o); tell (pr.importSamples (o, q, add)); if (pr.getSet (o) == before) return;
        if (view.mode (o) == mResonator) put (osc (o, oExc), 1); if (page == o) { sub = 2; setPage (page); }
    }
    // Hardware-Patches: fehlen Samples, einmal nach dem Ordner fragen und ihn merken
    static File samplePlace() { return OsmiaProcessor::presetFolder().getChildFile ("Sample-Ordner.txt"); }
    void askPatches()
    {
        fc = std::make_unique<FileChooser> (u8 ("Patches ausw\xc3\xa4hlen (.qpat)"), lastDir.isDirectory() ? lastDir : File::getSpecialLocation (File::userHomeDirectory), "*.qpat");
        fc->launchAsync (FileBrowserComponent::openMode | FileBrowserComponent::canSelectFiles | FileBrowserComponent::canSelectMultipleItems, [sp = SafePointer<Panel> (this)] (const FileChooser& c) { if (sp == nullptr) return; Array<File> q; for (auto& x : c.getResults()) if (x.existsAsFile()) q.add (x); if (! q.isEmpty()) { sp->lastDir = q[0].getParentDirectory(); sp->takePatches (q); } });
    }
    void takePatches (const Array<File>& q)
    {
        auto find = std::make_shared<SampleFinder>(); MouseCursor::showWaitCursor(); if (const auto s = samplePlace().loadFileAsString().trim(); File::isAbsolutePath (s)) find->add (File (s)); const auto d = q[0].getParentDirectory(); find->add (d, false); find->add (d.getChildFile ("samples")); find->add (d.getParentDirectory().getChildFile ("samples")); MouseCursor::hideWaitCursor();
        const auto need = OsmiaProcessor::patchNeeds (q, *find); if (need.isEmpty()) { runPatches (q, find); return; }
        AlertWindow::showYesNoCancelBox (MessageBoxIconType::QuestionIcon, u8 ("Samples ausw\xc3\xa4hlen"), u8 ("F\xc3\xbcr diese Patches fehlen noch ") + String (need.size()) + u8 (" Samples, zum Beispiel \xe2\x80\x9e") + need[0].fromLastOccurrenceOf ("/", false, false) + u8 ("\xe2\x80\x9c. W\xc3\xa4hle den Ordner, in dem deine Samples liegen. Unterordner werden mit durchsucht, und Osmia merkt sich den Ordner."), u8 ("Ordner w\xc3\xa4hlen"), "Ohne Samples", "Abbrechen", this,
            ModalCallbackFunction::create ([sp = SafePointer<Panel> (this), q, find] (int r) { if (sp == nullptr || r == 0) return; if (r == 2) { sp->runPatches (q, find); return; } sp->askPlace (q, find); }));
    }
    void askPlace (const Array<File>& q, std::shared_ptr<SampleFinder> find)
    {
        fc = std::make_unique<FileChooser> ("Ordner mit den Samples", lastDir);
        fc->launchAsync (FileBrowserComponent::openMode | FileBrowserComponent::canSelectDirectories, [sp = SafePointer<Panel> (this), q, find] (const FileChooser& c) { const auto d = c.getResult(); if (sp == nullptr || ! d.isDirectory()) return; MouseCursor::showWaitCursor(); find->add (d); MouseCursor::hideWaitCursor(); if (OsmiaProcessor::presetFolder().createDirectory()) samplePlace().replaceWithText (d.getFullPathName()); sp->runPatches (q, find); });
    }
    void runPatches (const Array<File>& q, std::shared_ptr<SampleFinder> find)
    {
        StringArray rep; MouseCursor::showWaitCursor(); const auto made = OsmiaProcessor::importPatches (q, *find, rep); MouseCursor::hideWaitCursor(); if (page != pgSounds) { back = page; setPage (pgSounds); } sounds.search.setText ({}, false); sounds.cat = 1; if (! made.isEmpty()) pr.loadUser (made[0]); sounds.scan(); sounds.sync(); timerCallback();
        String t; t << made.size() << (made.size() == 1 ? " Klang" : u8 (" Kl\xc3\xa4nge")) << u8 (" importiert. Du findest sie unter \xe2\x80\x9e" "Eigene\xe2\x80\x9c."); sounds.note = String (made.size()) + " importiert."; if (! rep.isEmpty()) { const auto file = OsmiaProcessor::presetFolder().getChildFile ("Import-Bericht.txt"); file.replaceWithText (rep.joinIntoString ("\n")); auto l = StringArray::fromLines (rep.joinIntoString ("\n")); const int n = l.size(); if (n > 16) { l.removeRange (15, n); l.add (u8 ("\xe2\x80\xa6 alles Weitere steht in Import-Bericht.txt im Klang-Ordner.")); } t << u8 ("\n\nNicht \xc3\xbc" "bernommen oder ersetzt:\n") << l.joinIntoString ("\n"); }
        if (sayImport) AlertWindow::showMessageBoxAsync (made.isEmpty() ? MessageBoxIconType::WarningIcon : MessageBoxIconType::InfoIcon, "Osmia", t); repaint();
    }
    bool sayImport = true;
    static bool isPatch (const String& f) { return File (f).hasFileExtension ("qpat"); }
    bool isInterestedInFileDrag (const StringArray& f) override { for (auto& x : f) if (isPatch (x)) return true; if (page > pgOsc3 || view.mode (page) == mWaveform) return false; for (auto& x : f) if (File (x).hasFileExtension ("wav;aif;aiff;flac;mp3;ogg")) return true; return false; }
    void filesDropped (const StringArray& f, int, int) override
    {
        Array<File> q; for (auto& x : f) if (isPatch (x)) q.add (File (x)); if (! q.isEmpty()) { takePatches (q); return; } for (auto& x : f) if (File (x).hasFileExtension ("wav;aif;aiff;flac;mp3;ogg")) q.add (File (x)); if (q.isEmpty() || page > pgOsc3) return; const int m = view.mode (page);
        if (m == mParticle || m == mResonator) takeSamples (page, q, sub == 2 && pr.getSet (page) != builtInSet()); else { tell (pr.importTable (page, q[0], false)); setPage (page); }
    }

    //--- Bedienfeld
    PKnob* add (int x, int y, int w, int h, bool big, std::function<void()> t) { auto* k = pk.add (new PKnob (pr, big)); k->touched = t; addAndMakeVisible (k); k->setBounds (x, y, w, h); return k; }
    static int oscX (int o) { return 16 + o * 222; }
    void show (int p) { if (p == pgLfo && view.kxOn) { view.kxOn = false; page = -1; } if (page != p) setPage (p); }
    void buildPanel()
    {
        for (int o = 0; o < kOscs; ++o)
        {
            const int x = oscX (o); auto t = [this, o] { show (o); }; const int px[7] = { 14, 132, 72, 6, 140, 14, 132 }, y[7] = { 24, 24, 88, 104, 104, 184, 184 };   // Semitone, Fine, grosser Knopf, daneben, darunter
            for (int j = 0; j < 7; ++j) kOsc[o][j] = add (x + px[j], py + y[j], 72, j == 2 ? 90 : 66, j == 2, t);
            for (int m = 0; m < 5; ++m) { auto* b = modes.add (new TextButton (modeNames()[(size_t) m])); b->setComponentID ("mode" + String (o + 1) + String (m)); b->setBounds (m < 2 ? x + 8 + m * 102 : x + (m == 2 ? 8 : m == 3 ? 68 : 150), py + (m < 2 ? 260 : 288), m < 2 ? 98 : m == 3 ? 78 : 56, 24); b->onClick = [this, o, m] { setMode (o, m); }; addAndMakeVisible (b); }
        }
        for (int o = 0; o < kOscs; ++o) { kLev[o] = add (688, py + 32 + o * 78, 66, 70, false, [this, o] { show (o); }); kLev[o]->bind (osc (o, oLevel), "Osc " + String (o + 1), cream); }
        routing.setBounds (688, py + 288, 66, 24); routing.onClick = [this] { view.former = true; setPage (pgFilter); }; addAndMakeVisible (routing);
        auto ft = [this] { if (page != pgFilter || view.former) { view.former = false; setPage (pgFilter); } }; const int id[6] = { pCut1, pRes1, pType1, pCut2, pRes2, pType2 }; const char* fn[6] = { "Cutoff 1", "Resonance 1", "Type 1", "Cutoff 2", "Resonance 2", "Type 2" };
        for (int f = 0; f < 2; ++f) { const int y = py + 24 + f * 146; kFil[f * 3] = add (768, y + 18, 84, 98, true, ft); kFil[f * 3 + 1] = add (852, y, 86, 68, false, ft); kFil[f * 3 + 2] = add (852, y + 70, 86, 68, false, ft); }
        for (int j = 0; j < 6; ++j) kFil[j]->bind (id[j], fn[j], j < 3 ? modeCol[0] : modeCol[4]);
        linkB.setTitle ("Filter Link"); linkB.setBounds (772, py + 148, 84, 26); linkB.onClick = [this] { auto& q = view.par (pLink); q.beginChangeGesture(); q.setValueNotifyingHost (q.convertTo0to1 ((float) (((int) view.get (pLink) + 1) % 8))); q.endChangeGesture(); view.former = false; setPage (pgFilter); }; addAndMakeVisible (linkB);
        for (int r = 0; r < 2; ++r) for (int j = 0; j < 6 - r; ++j) kEnv[r][j] = add (950 + j * 52, py + 24 + r * 92, 52, 62, false, [this, r] { const int e = r ? envB[pair] : envA[pair]; if (page != pgEnv || view.tab != e) { view.tab = e; setPage (pgEnv); } });
        kMaster = pk.add (new PKnob (pr.main(), false)); addAndMakeVisible (kMaster); kMaster->setBounds (1210, py + 116, 52, 62); kMaster->bind (pMaster, "Master", cream); envSelect.setBounds (1196, py + 89, 62, 22); envSelect.onClick = [this] { pair = (pair + 1) % 3; view.tab = envA[pair]; bindEnv(); setPage (pgEnv); }; addAndMakeVisible (envSelect);
        const int did[3] = { pDfType, pDfAmt, pDfCol }; const char* dn[3] = { "Type", "Amount", "Color" }; for (int j = 0; j < 3; ++j) { kDf[j] = add (950 + j * 53, py + 228, 52, j == 1 ? 72 : 64, j == 1, [this] { if (page != pgFilter || ! view.former) { view.former = true; setPage (pgFilter); } }); kDf[j]->bind (did[j], dn[j], modeCol[1]); }
        for (int j = 1; j < 3; ++j) kLfo[j] = add (1108 + j * 51, py + 228, 50, 64, false, [this] { show (pgLfo); });
        lfoPick = add (1112, py + 228, 48, 64, false, {}); lfoPick->name = "Select"; lfoPick->s.setTitle ("LFO Auswahl"); lfoPick->s.setRange (1, 6, 1); lfoPick->s.setValue (1, dontSendNotification);
        lfoPick->s.onValueChange = [this] { pickLfo ((int) lfoPick->s.getValue() - 1); show (pgLfo); }; bindEnv(); pickLfo (0);
    }
    void bindEnv() { const char* n[] = { "Attack", "Decay", "Sustain", "Release", "Velocity", "Amount" }; for (int r = 0; r < 2; ++r) { const int e = r ? envB[pair] : envA[pair]; for (int j = 0; j < 6 - r; ++j) kEnv[r][j]->bind (env (e, j), n[j], envCol[e]); } }
    void pickLfo (int l) { view.lfoSel = l; lfoPick->s.setValue (l + 1, dontSendNotification); if (kLfo[1]) { kLfo[1]->bind (view.lfoSpeed (l), "Speed", envCol[l]); kLfo[2]->bind (osmia::lfo (l, 2), "Amount", envCol[l]); } if (page == pgLfo) MessageManager::callAsync ([sp = SafePointer<Panel> (this)] { if (sp && sp->page == pgLfo) sp->setPage (pgLfo); }); repaint(); }
    String mname (int o, int j) { const int m = view.mode (o); if (m != mKernel) return macroName (m, j); const auto K = pr.getPatch (o); return String (kmacroName (K.data(), j)); }
    std::function<String()> mtext (int o, int j) { return [this, o, j] { const int m = view.mode (o); const bool alt = (m == mWavetable && j == 4 && (int) view.get (osc (o, oTrvM)) == 5) || (m == mParticle && j == 3 && view.get (osc (o, oPitM)) > 2.5f); return String (macroText (m, j, view.get (osc (o, oM0 + j)), alt)); }; }
    void bindOsc (int o)
    {
        const int m = shown[o] = view.mode (o); const auto c = modeCol[m]; kOsc[o][0]->bind (osc (o, oSemi), "Semitone", c); kOsc[o][1]->bind (osc (o, oFine), "Fine Pitch", c);
        for (int j = 0; j < kMacros; ++j) { kOsc[o][2 + j]->bind (osc (o, oM0 + j), mname (o, j), c, mtext (o, j)); kOsc[o][2 + j]->s.setDoubleClickReturnValue (true, macroDefault (m, j)); } for (int k = 0; k < 5; ++k) { modes[o * 5 + k]->setColour (TextButton::buttonOnColourId, modeCol[k]); modes[o * 5 + k]->setToggleState (k == m, dontSendNotification); } repaint();
    }
    void put (int id, float v) { auto& q = view.par (id); q.beginChangeGesture(); q.setValueNotifyingHost (q.convertTo0to1 (v)); q.endChangeGesture(); }
    void setTemplate (int o, int t) { const auto& T = ktemplates()[(size_t) t]; pr.setPatch (o, templatePatch (t)); for (int j = 0; j < kMacros; ++j) put (osc (o, oM0 + j), T.knob[(size_t) j]); pr.kernelEdited(); bindOsc (o); MessageManager::callAsync ([sp = SafePointer<Panel> (this)] { if (sp) sp->setPage (sp->page); }); }
    void setMode (int o, int m)      // neue Synthese: Klangregler auf deren Grundstellung
    {
        if (view.mode (o) != m) { if (m == mKernel) pr.setPatch (o, templatePatch (1)); put (osc (o, oMode), (float) m); for (int j = 0; j < kMacros; ++j) put (osc (o, oM0 + j), macroDefault (m, j)); put (osc (o, oSpread), stereoDefault (m)); put (osc (o, oWarp), jitterDefault (m)); }
        bindOsc (o); setPage (o);
    }

    //--- Display
    static bool common (int p) { return p == pBpm || p == pMaster || (p >= pLyMode && p <= pLyTr2); }      // gelten fuer beide Layer
    Knob* knob (int slot, int p, String n, Colour c, std::function<float()> lv = {}) { auto* k = knobs.add (new Knob (common (p) ? pr.main() : pr, p, n, c, lv)); addAndMakeVisible (k); const int dy = page <= pgOsc3 && view.mode (page) == mKernel ? 34 : 0; k->setBounds (slot < 3 ? 32 : W - 32 - 122, top + (dy ? 42 : 10) + (slot % 3) * (dy ? 103 : 114), 122, dy ? 102 : 113); return k; }
    void cellRow (std::vector<std::pair<int, String>> v, Colour c) { const int x0 = 16 + side + 6, w = W - 2 * x0, n = (int) v.size(), cw = jmin (170, (w - (n - 1) * 8) / n), off = (w - n * cw - (n - 1) * 8) / 2; for (int i = 0; i < n; ++i) { auto* q = cells.add (new Cell (common (v[(size_t) i].first) ? pr.main() : pr, v[(size_t) i].first, v[(size_t) i].second, c)); addAndMakeVisible (q); q->setBounds (x0 + off + i * (cw + 8), top + viewH + 6, cw, 47); } }
    void tabRow (Names n, int sel, int y, std::function<void (int)> f) { const int c = (int) n.size(), w = 116, x = W / 2 - (c * (w + 4) - 4) / 2; for (int i = 0; i < c; ++i) { auto* q = tabs.add (new TextButton (n[(size_t) i])); q->setToggleState (i == sel, dontSendNotification); q->onClick = [this, i, f] { MessageManager::callAsync ([sp = SafePointer<Panel> (this), i, f] { if (sp) { f (i); sp->setPage (sp->page); } }); }; addAndMakeVisible (q); q->setBounds (x + i * (w + 4), y, w, 28); } }
    void setPage (int p)
    {
        page = p; knobs.clear(); cells.clear(); rows.clear(); tabs.clear(); for (int i = 0; i < 10; ++i) nav[i]->setToggleState (i == p, dontSendNotification);
        const bool ker = p <= pgOsc3 && view.mode (p) == mKernel, deep = ker && ktab > 0, two = p == pgFilter || p == pgEnv || p == pgFx || p == pgLfo || p == pgArp || p == pgLayer || ker; view.page = p; view.setVisible (p != pgMatrix && p != pgSounds && ! deep); kpage.setVisible (deep); ktpl.setVisible (ker);  sounds.setVisible (p == pgSounds); const int om = p <= pgOsc3 ? view.mode (p) : -1; if (om != mParticle && om != mResonator) sub = jmin (sub, 1); if (om == mResonator) sub = jmin (sub, 2);
        load.setButtonText (om == mParticle || om == mResonator ? "Samples laden" : "Wavetable laden"); load.setEnabled (om >= 0 && om != mWaveform); load.setAlpha (load.isEnabled() ? 1.0f : 0.35f); zmap.setVisible (false); preset.setToggleState (p == pgSounds, dontSendNotification); if (p == pgSounds) { repaint(); return; } view.setBounds (16 + side, top + 4 + (two ? 32 : 0), W - 2 * (16 + side), viewH - (two ? 32 : 0)); auto& L = pr.live(); const int low = top + viewH + 8;
        if (p <= pgOsc3)
        {
            const int m = view.mode (p); const auto c = modeCol[m];
            if (ker)
            {
                Names t { "Klang" }; for (int k = 1; k <= kKern; ++k) t.push_back ("Kernel " + std::to_string (k)); t.push_back ("Makros"); tabRow (t, ktab, top + 6, [this] (int i) { ktab = i; }); for (int i = 0; i < tabs.size(); ++i) { tabs[i]->setComponentID ("ktab" + String (i)); tabs[i]->setBounds (244 + i * 110, top + 6, 106, 28); }
                ktpl.setSelectedId (1 + (int) pr.kget (p, kTpl), dontSendNotification); ktpl.setBounds (32, top + 6, 170, 28); if (deep) { kpage.build (p, ktab); repaint(); return; }
            }
            for (int j = 0; j < kMacros; ++j) knob (j, osc (p, oM0 + j), mname (p, j), c, [&L, p, j] { return L.on ? L.macro[p][j].load() : -1.0f; })->text = mtext (p, j);
            knob (5, osc (p, oLevel), "Level", c); std::vector<std::pair<int, String>> v;
            if (m == mWavetable || m == mParticle || m == mResonator) for (int i = 0; i < (m == mWavetable ? 2 : m == mResonator ? 3 : 4); ++i) { const char* tn[] = { "Klang", "Timbre", "Samples", "Pitch Map" }; auto* q = tabs.add (new TextButton (tn[i])); q->setComponentID ("sub" + String (i)); q->setColour (TextButton::buttonOnColourId, c); q->setToggleState (sub == i, dontSendNotification); q->onClick = [this, i] { MessageManager::callAsync ([sp = SafePointer<Panel> (this), i] { if (sp) { sp->sub = i; sp->setPage (sp->page); } }); }; addAndMakeVisible (q); q->setBounds (176 + i * 80, top + viewH - 24, 76, 23); }
            if (sub == 2 && (m == mParticle || m == mResonator))
            {
                view.setVisible (false); zmap.setBounds (view.getBounds()); zmap.sync (p); zmap.setVisible (true); for (auto* q : tabs) q->toFront (false); const bool own = pr.getSet (p) != builtInSet();
                const String n[] = { "Laden", u8 ("Hinzuf\xc3\xbcgen"), "Verteilen", "Zone entfernen", "Internes Sample" }; std::function<void()> f[] = { [this] { askSamples (false); }, [this] { askSamples (true); }, [this] { spreadZones (zmap.z); zmap.sel = 0; zmap.commit(); }, [this] { zmap.remove(); }, [this] { pr.setSet (page, builtInSet()); pr.kernelEdited(); } };
                for (int i = 0; i < 5; ++i) { auto* q = tabs.add (new TextButton (n[i])); q->setComponentID ("zone" + String (i)); q->setEnabled (i == 0 || own); q->setAlpha (i == 0 || own ? 1.0f : 0.35f); q->onClick = [this, h = f[i]] { MessageManager::callAsync ([sp = SafePointer<Panel> (this), h] { if (sp) { h(); if (sp->page <= pgOsc3) sp->setPage (sp->page); } }); }; addAndMakeVisible (q); q->setBounds (W / 2 - 390 + i * 157, top + viewH + 8, 152, 29); }
                repaint(); return;
            }
            if (sub == 3 && m == mParticle) { for (int k = 0; k < 6; ++k) v.push_back ({ osc (p, oMap + k), "Halbton " + String (k + 1) }); v.push_back ({ osc (p, oPitM), "Pitch Mode" }); cellRow (v, c); repaint(); return; }
            if (sub == 1 && m != mWaveform && m != mKernel)
            {
                if (m == mWavetable) v = { { osc (p, oBril), "Brilliance" }, { osc (p, oKtrk), "Keytrack" }, { osc (p, oPhase), "Phase" }, { osc (p, oFx), "FX Typ" }, { osc (p, oTrvM), "Travel Mode" }, { osc (p, oWrap), "Tabellenende" }, { osc (p, oStep), "Wellen" }, { osc (p, oQual), "Mode" } };
                else if (m == mParticle) v = { { osc (p, oSmpM), "Sample Mode" }, { osc (p, oPitM), "Pitch Mode" }, { osc (p, oGTrv), "Travel Mode" }, { osc (p, oGate), "Gate Length" }, { osc (p, oGAtk), "Attack" }, { osc (p, oGDec), "Decay" } };
                else v = { { osc (p, oColM), "Timbre Mode" }, { osc (p, oSprM), "Spread Mode" }, { osc (p, oSkew), "Skew" }, { osc (p, oQCur), "Q Curve" }, { osc (p, oHiC), "HiCut" }, { osc (p, oF0), "F0 Boost" }, { osc (p, oAtk), "Attack" }, { osc (p, oAcc), "Acceleration" } };
                cellRow (v, c); repaint(); return;
            }
            if (m == mWaveform) { for (int k = 0; k < 4; ++k) v.push_back ({ osc (p, oSt1 + k), "Semitone " + String (k + 1) }); v.push_back ({ osc (p, oRst), "Phase" }); }
            if (m == mWavetable) { v.push_back ({ osc (p, oTable), "Wavetable" }); v.push_back ({ osc (p, oWarp), "Bend" }); }
            if (m == mParticle) v.push_back ({ osc (p, oWarp), "Jitter" });
            if (m == mResonator) { v.push_back ({ osc (p, oExc), "Anreger" }); v.push_back ({ osc (p, oDcy), "Repeat Decay" }); }
            if (m == mWavetable || m == mKernel) { v.push_back ({ osc (p, oUnison), "Unison" }); v.push_back ({ osc (p, oDetune), "Unison Detune" }); }
            v.push_back ({ osc (p, oSpread), "Stereo" }); v.push_back ({ osc (p, oPan), "Pan" }); v.push_back ({ osc (p, oDest), "Ziel" }); cellRow (v, c);
        }
        else if (p == pgFilter)
        {
            tabRow ({ "Dual Filter", "Digi Former" }, view.former, top + 6, [this] (int i) { view.former = i == 1; });
            if (view.former) { const auto c = modeCol[1]; knob (0, pDfAmt, "Amount", c, [&L] { return L.on ? L.former[0].load() : -1.0f; }); knob (1, pDfCol, "Color", c, [&L] { return L.on ? L.former[1].load() : -1.0f; }); cellRow ({ { pDfType, "Typ" }, { pRouting, "Routing" }, { osc (0, oDest), "Osc 1 Ziel" }, { osc (1, oDest), "Osc 2 Ziel" }, { osc (2, oDest), "Osc 3 Ziel" }, { pRing12, "RingMod 1 > 2" }, { pRing13, "RingMod 1 > 3" } }, c); }
            else
            {
                const char* t[] = { "Cutoff ", "Resonance ", "Env Amount " }; auto* cp = pr.state.getParameter ("cut1");
                for (int f = 0; f < 2; ++f) { const auto c = f ? modeCol[4] : modeCol[0]; knob (f * 3, f ? pCut2 : pCut1, t[0] + String (f + 1), c, [&L, cp, f] { return L.on ? cp->convertTo0to1 (jlimit (kCutMin, 19912.2f, L.cut[f].load())) : -1.0f; }); knob (f * 3 + 1, f ? pRes2 : pRes1, t[1] + String (f + 1), c); knob (f * 3 + 2, env (1 + f, eAmt), t[2] + String (f + 1), c); }
                cellRow ({ { pType1, "Typ 1" }, { pModel1, "Modell 1" }, { pLink, "Link" }, { pDrive, "Drive" }, { pKey1, "Key Track 1" }, { pKey2, "Key Track 2" }, { pModel2, "Modell 2" }, { pType2, "Typ 2" } }, modeCol[0]);
            }
        }
        else if (p == pgEnv)
        {
            const int e = view.tab; for (int q = 0; q < 3; ++q) if (envA[q] == e || envB[q] == e) if (q != pair) { pair = q; bindEnv(); }
            const char* n[] = { "Attack", "Decay", "Sustain", "Release", "Velocity", "Amount" }; for (int j = 0; j < 6; ++j) knob (j, env (e, j), n[j], envCol[e]); tabRow (envNames(), e, top + 6, [this] (int i) { view.tab = i; }); std::vector<std::pair<int, String>> ec { { env (e, eDly), "Delay" }, { env (e, eLoop), "Loop Mode" } }; if (e == 0) for (auto& q : std::vector<std::pair<int, String>> { { pRwOn, "Rewind" }, { pRwSpeed, "Rewind Speed" }, { pRwTime, "Max Time" }, { pRwMix, "Rewind Mix" } }) ec.push_back (q); cellRow (ec, envCol[e]);
        }
        else if (p == pgLfo && view.kxOn)
        {
            const auto c = modeCol[4]; const bool sy = view.get (pKxSync) > 0.5f; lfoTabs(); knob (0, sy ? pKxDiv : pKxRate, sy ? "Speed Ratio" : "Speed", c); knob (1, pKxBlend, "Blend", c); knob (2, pKxWarp, "Warp", c); knob (3, pKxAmt, "Amount", c); knob (4, pKxEntropy, "Entropy", c); knob (5, pKxSlew, "Slew", c);
            cellRow ({ { pKxMode, "Mode" }, { pKxSync, "Sync" }, { pKxPhase, "Phase" }, { pKxDelay, "Delay" }, { pKxEnv, "Envelope" }, { pKxNA, "Schritte A" }, { pKxNB, "Schritte B" } }, c);
        }
        else if (p == pgLfo) { lfoTabs(); const int l = view.lfoSel; const bool sy = view.get (osmia::lfo (l, lSync)) > 0.5f; const int au = (int) view.get (aud (l, aOn)); knob (0, view.lfoSpeed (l), au == 2 ? u8 ("Verh\xc3\xa4ltnis") : String (au ? "Frequenz" : sy ? "Speed Ratio" : "Speed"), envCol[l]); knob (1, osmia::lfo (l, 2), "Amount", envCol[l]); knob (2, osmia::lfo (l, lWarp), "Warp", envCol[l]); knob (3, pGlide, "Glide", cream); knob (4, pBend, "Pitchbend", cream); knob (5, pPitchVar, "PitchVar", cream); std::vector<std::pair<int, String>> lc { { osmia::lfo (l, 0), "LFO " + String (l + 1) + " Form" }, { aud (l, aOn), "Audio" }, { osmia::lfo (l, lPol), "Polarity" }, au ? std::pair<int, String> { aud (l, aFine), "Fine" } : std::pair<int, String> { osmia::lfo (l, lSync), "Sync" }, { osmia::lfo (l, lMode), "Mode" }, { osmia::lfo (l, lPhase), "Phase" }, { osmia::lfo (l, lDelay), "Delay" }, { osmia::lfo (l, lFade), "Attack" }, { osmia::lfo (l, lDecay), "Decay" } }; if (au) lc.erase (lc.begin() + 4); cellRow (lc, envCol[l]); }
        else if (p == pgMatrix) { for (int s = 0; s < 8; ++s) { auto* r = rows.add (new Row (pr, bank * 8 + s)); addAndMakeVisible (r); r->setBounds (60, top + 38 + s * 34, W - 120, 29); } tabRow ({ "1-8", "9-16", "17-24", "25-32", "33-40" }, bank, low + 6, [this] (int i) { bank = i; }); }
        else if (p == pgLayer && view.voicePage)
        {
            const auto c = modeCol[4]; voiceTabs(); knob (0, pUni, "Unisono", c); knob (1, pUniDet, "Uni Detune", c); knob (2, pUniPan, "Uni Pan", c); knob (3, pUniDelay, "Uni Delay", c); knob (4, pGlide, "Glide", c); knob (5, pPitchVar, "PitchVar", c); cellRow ({ { pVoice, "Stimmen" }, { pGlideType, "Glide Type" }, { pBend, "Pitchbend" } }, c);
        }
        else if (p == pgLayer)
        {
            voiceTabs();
            const Colour a = modeCol[0], b = modeCol[2]; knob (0, pLyVol1, "Volume 1", a); knob (1, pLyPan1, "Pan 1", a); knob (2, pLyTr1, "Transpose 1", a); knob (3, pLyVol2, "Volume 2", b); knob (4, pLyPan2, "Pan 2", b); knob (5, pLyTr2, "Transpose 2", b);
            cellRow ({ { pLyMode, "Mode" }, { pLyCtl, "Controller" }, { pLyVoc1, "Stimmen 1" }, { pLyVoc2, "Stimmen 2" }, { pLyLo1, "L1 Min Key" }, { pLyHi1, "L1 Max Key" }, { pLyLo2, "L2 Min Key" }, { pLyHi2, "L2 Max Key" } }, cream);
            const String n[] = { "Layer 1 nach 2 kopieren", "Layer tauschen" }; for (int i = 0; i < 2; ++i) { auto* q = tabs.add (new TextButton (n[i])); q->setComponentID ("laytool" + String (i)); q->onClick = [this, i] { pr.main().keepLayers(); pr.main().copyLayer (i == 1); }; addAndMakeVisible (q); q->setBounds (W / 2 + 40 + i * 188, top + 6, 180, 28); }
        }
        else if (p == pgArp)
        {
            {   // Reiter: Arpeggiator, die drei Notenspuren, acht Parameterspuren, Werkzeuge
                Names t { "Arpeggiator", "Noten", "Velocity", "Gate" }; for (int k = 1; k <= 8; ++k) t.push_back ("P" + std::to_string (k)); tabRow (t, view.seqLane + 1, top + 6, [this] (int i) { view.seqLane = i - 1; pr.recStep = -1; }); int x = 178; for (int i = 0; i < tabs.size(); ++i) { const int w = i == 0 ? 104 : i < 4 ? 74 : 38; tabs[i]->setComponentID ("seq" + String (i)); tabs[i]->setBounds (x, top + 6, w, 28); x += w + 4; }
                if (view.seqLane >= 0) { const String n[] = { "Aufnahme", "Zufall", "Leeren" }; std::function<void()> f[] = { [this] { pr.recStep = pr.recStep.load() < 0 ? 0 : -1; }, [this] { dice(); }, [this] { const int l = view.laneOf(); for (int k = 0; k < kSteps; ++k) { pr.pset (sq (l, k), initPattern()[(size_t) sq (l, k)]); if (l == qPitch) pr.pset (sq (qOn, k), 1); } pr.kernelEdited(); } }; x += 12; for (int i = 0; i < 3; ++i) { auto* q = tabs.add (new TextButton (n[i])); q->setComponentID ("seqtool" + String (i)); q->setColour (TextButton::buttonOnColourId, hot); q->onClick = f[i]; addAndMakeVisible (q); q->setBounds (x, top + 6, 74, 28); x += 78; } }
            }
            const auto c = modeCol[0]; if (view.seqLane >= 0) { knob (0, pBpm, "Tempo", c); knob (1, pArpGate, "Gate", c); knob (2, pArpSwing, "Swing", c); knob (3, pSeqN, u8 ("L\xc3\xa4nge"), c); knob (4, pSeqRoot, "Scale Root", c); knob (5, pGlide, "Glide", c); cellRow ({ { pArpOn, "Modus" }, { pArpLatch, "Latch" }, { pArpLen, "Step Length" }, { pSeqDir, "Direction" }, { pSeqReset, "Reset" }, { pSeqScale, "Scale" }, { pVoice, "Stimmen" } }, c); repaint(); return; }
            knob (0, pBpm, "Tempo", c); knob (1, pArpGate, "Gate", c); knob (2, pArpSwing, "Swing", c); knob (3, pArpOct, "Octaves", c); knob (4, pArpSteps, "Steps", c); knob (5, pArpReset, "Reset", c);
            cellRow ({ { pArpOn, "Modus" }, { pArpLatch, "Latch" }, { pArpLen, "Step Length" }, { pArpPat, "Pattern" }, { pArpAlgo, "Algorithm" }, { pArpSort, "Sort Order" }, { pArpVel, "Velocity" }, { pVoice, "Stimmen" } }, c);
        }
        else
        {
            Names t; for (int k = 0; k < 5; ++k) t.push_back (std::to_string (k + 1) + "  " + fxNames()[(size_t) view.get (pFx1 + k)]); t.push_back ("Routing"); tabRow (t, view.fxSel, top + 6, [this] (int i) { view.fxSel = i; }); for (int i = 0; i < tabs.size(); ++i) tabs[i]->setComponentID ("fxtab" + String (i));
            const auto c = modeCol[2]; if (view.fxSel == 5) { for (int k = 0; k < 3; ++k) knob (k, pLane1 + k, "Lane " + String (k + 1), c); cellRow ({ { pFxRoute, "Routing" }, { pFx1, "Effekt 1" }, { pFx1 + 1, "Effekt 2" }, { pFx1 + 2, "Effekt 3" }, { pFx1 + 3, "Effekt 4" }, { pFx1 + 4, "Effekt 5" }, { pPatch, "Preset-Pegel" } }, c); for (int k = 0; k < 5; ++k) once (cells[k + 1], k); repaint(); return; }
            const int ft = view.fxType(), slot = view.fxSel; std::vector<std::pair<int, String>> k, v { { pFx1 + slot, "Typ" } }; const bool ds = view.get (pDlySync) > 0.5f, ln = view.get (pDlyLink) > 0.5f;
            switch (ft)
            {
                case fxPhaser:  k = { { pPhMix, "Dry/Wet" }, { pPhRate, "Speed" }, { pPhDepth, "Depth" }, { pPhFb, "Feedback" }, { pPhFreq, "Center" }, { pPhPhase, "Phase Diff" } }; v.push_back ({ pPhModel, "Bauart" }); v.push_back ({ pPhStages, "Stages" }); v.push_back ({ pPhShape, "Shape" }); if (view.get (pPhModel) > 0.5f) v.push_back ({ pPhQ, "Width" }); break;
                case fxFlanger: k = { { pFlMix, "Dry/Wet" }, { pFlRate, "Speed" }, { pFlDepth, "Depth" }, { pFlFb, "Feedback" }, { pFlDelay, "Delay" }, { pFlPhase, "Phase Diff" } }; v.push_back ({ pFlShape, "Shape" }); break;
                case fxChorus:  k = { { pChorus, "Dry/Wet" }, { pChoRate, "Speed" }, { pChoDepth, "Depth" }, { pChoFb, "Feedback" }, { pChoDelay, "Delay" } }; v.push_back ({ pChoStages, "Stages" }); break;
                case fxDrive:   k = { { pDrMix, "Dry/Wet" }, { pDrAmt, "Amount" }, { pDrTone, "Tone" }, { pDrGain, "Gain" } }; v.push_back ({ pDrType, "Kennlinie" }); break;
                case fxDelay:   k = { { pDlyMix, "Dry/Wet" }, { ds ? pDlyDivL : pDlyTime, ln ? "Delay" : "Delay L" }, { pDlyFb, "Feedback" }, { pDlyPing, "PingPong" }, { pDlyLow, "Low Cut" }, { pDlyHigh, "High Cut" } }; v.push_back ({ pDlySync, "Sync" }); v.push_back ({ pDlyLink, "LR Linked" }); if (! ln) v.push_back ({ ds ? pDlyDivR : pDlyTimeR, "Delay R" }); break;
                case fxReverb:  k = { { pRevMix, "Gain" }, { pRevSize, "Time" }, { pRevColor, "Color" }, { pRevPre, "Predelay" }, { pRevRate, "Mod Rate" }, { pRevDepth, "Mod Depth" } }; break;
                case fxEq:      k = { { pEqLoG, "Low Gain" }, { pEqM1G, "Mid 1 Gain" }, { pEqM2G, "Mid 2 Gain" }, { pEqHiG, "High Gain" }, { pEqM1Q, "Mid 1 Q" }, { pEqM2Q, "Mid 2 Q" } }; v.push_back ({ pEqLoF, "Low Freq" }); v.push_back ({ pEqM1F, "Mid 1 Freq" }); v.push_back ({ pEqM2F, "Mid 2 Freq" }); v.push_back ({ pEqHiF, "High Freq" }); break;
                case fxComp:    k = { { pCoThr, "Threshold" }, { pCoRatio, "Ratio" }, { pCoIn, "Input Gain" }, { pCoOut, "Output Gain" }, { pCoAtt, "Attack" }, { pCoRel, "Release" } }; v.push_back ({ pCoAuto, "Auto Gain" }); break;
                case fxTrem:    { const bool ts = view.get (pTrSync) > 0.5f; k = { { pTrDepth, "Depth" }, { ts ? pTrDiv : pTrRate, ts ? "Speed Ratio" : "Speed" }, { pTrPhase, "Phase Diff" }, { pTrSmooth, "Smooth" } }; v.push_back ({ pTrShape, "Shape" }); v.push_back ({ pTrSync, "Sync" }); break; }
                default: break;
            }
            for (int i = 0; i < (int) k.size(); ++i) knob (i, k[(size_t) i].first, k[(size_t) i].second, c); cellRow (v, c); once (cells[0], slot);
        }
        repaint();
    }
    void voiceTabs() { tabRow ({ "Layer", "Stimmen" }, view.voicePage, top + 6, [this] (int i) { view.voicePage = i == 1; }); for (int i = 0; i < 2; ++i) { tabs[i]->setComponentID ("voicetab" + String (i)); tabs[i]->setTopLeftPosition (180 + i * 120, top + 6); } }
    void lfoTabs() { tabRow ({ "LFO 1-6", "Komplex" }, view.kxOn, top + 6, [this] (int i) { view.kxOn = i == 1; }); for (int i = 0; i < 2; ++i) tabs[i]->setComponentID ("lfotab" + String (i)); }
    void dice()      // zufaellige Spur, Tonhoehen aus Moll-Pentatonik, wenn keine Tonleiter gewaehlt ist
    {
        auto& q = Random::getSystemRandom(); const int l = view.laneOf(), n = (int) view.get (pSeqN); static const int pent[] = { -12, -5, 0, 0, 0, 3, 5, 7, 10, 12, 15 };
        for (int k = 0; k < n; ++k) { pr.pset (sq (l, k), l == qPitch ? (float) (view.get (pSeqScale) < 0.5f ? pent[q.nextInt (11)] : q.nextInt (25) - 12) : l == qVel ? 0.35f + 0.65f * q.nextFloat() : l == qGate ? 0.15f + 0.85f * q.nextFloat() : 2 * q.nextFloat() - 1); if (l == qPitch) pr.pset (sq (qOn, k), k == 0 || q.nextFloat() < 0.8f ? 1.0f : 0.0f); } pr.kernelEdited();
    }
    // Jeder Effekttyp nur einmal: derselbe Typ auf einem anderen Platz wird frei
    void once (Cell* q, int slot) { q->c->onChange = [this, slot] { const int t = (int) view.get (pFx1 + slot); if (t) for (int k = 0; k < 5; ++k) if (k != slot && (int) view.get (pFx1 + k) == t) put (pFx1 + k, 0); }; }
    int shape() const { uint32 h = 0; for (int k = 0; k < 5; ++k) h = h * 11 + (uint32) view.get (pFx1 + k); for (int q : { (int) pDlySync, (int) pDlyLink, (int) pTrSync, (int) pKxSync, (int) pPhModel }) h = h * 2 + (view.get (q) > 0.5f); for (int l = 0; l < kLfos; ++l) h = h * 7 + (uint32) (view.get (osmia::lfo (l, lSync)) > 0.5f) + 2 * (uint32) view.get (aud (l, aOn)); return (int) h; }      // aendert sich, wenn andere Regler gebraucht werden
    void timerCallback() override
    {
        { const bool two = pr.main().layerMode() > 0; for (auto* b : lay) b->setVisible (two); if (! two && &pr != &pr.main() && switchLayer) switchLayer (0); }
        if (const int h = shape(); h != form) { form = h; pickLfo (view.lfoSel); if (page == pgFx || (page == pgLfo && view.kxOn)) setPage (page); }
        if (page == pgArp && view.seqLane >= 0 && tabs.size() > 12) tabs[12]->setToggleState (pr.recStep.load() >= 0, dontSendNotification); if (page != pgArp && pr.recStep.load() >= 0) pr.recStep = -1;
        for (int o = 0; o < kOscs; ++o) if (view.mode (o) != shown[o]) { bindOsc (o); if (page == o) setPage (page); }
        if (const auto v = pr.setCount.load(); v != kseen) { kseen = v; for (int o = 0; o < kOscs; ++o) if (view.mode (o) == mKernel) { bindOsc (o); if (page == o) setPage (page); } }
        if (const auto v = pr.assets.load(); v != aseen) { aseen = v; if (zmap.isVisible() && zmap.part == 0 && zmap.seen != v) setPage (page); } if (zmap.isVisible()) zmap.repaint();
        if (const auto n = sounds.current(); preset.getButtonText() != n) { preset.setButtonText (n); sounds.grid.repaint(); }
        linkB.setButtonText (String (def (pLink).choices[(size_t) view.get (pLink)]));
        view.repaint(); repaint (16, 404, W - 32, 46); for (auto* k : knobs) if (k->live) k->s.repaint();
    }
    void box (Graphics& g, int x, int y, int w, int h, String t, Colour ac)
    {
        const auto r = Rectangle<int> (x, y, w, h).toFloat(); g.setGradientFill (ColourGradient (Colour (0xff18202d), 0, r.getY(), Colour (0xff0e131c), 0, r.getBottom(), false)); g.fillRoundedRectangle (r, 5); g.setColour (edge); g.drawRoundedRectangle (r.reduced (0.5f), 5, 1);
        g.setGradientFill (ColourGradient (ac.withAlpha (0.14f), 0, r.getY(), ac.withAlpha (0.0f), 0, r.getY() + 26, false)); g.fillRect (r.reduced (1, 1).withHeight (26)); g.setColour (ac); g.fillRect (r.getX() + 5, r.getY(), r.getWidth() - 10, 2.0f); g.setColour (cream.withAlpha (0.85f)); g.setFont (font (14, true)); g.drawText (t, x, y + 4, w, 17, Justification::centred);
    }
    void led (Graphics& g, float x, float y, bool on, Colour c, String t, int w = 60) { if (on) { g.setColour (c.withAlpha (0.3f)); g.fillEllipse (x - 2.5f, y - 2.5f, 12, 12); } g.setColour (on ? c.interpolatedWith (Colours::white, 0.3f) : edge); g.fillEllipse (x, y, 7, 7); g.setColour (on ? cream : dim); g.setFont (font (13, on)); g.drawText (t, Rectangle<float> (x + 11, y - 5, (float) w, 17), Justification::centredLeft); }
    void paint (Graphics& g) override
    {
        g.setGradientFill (ColourGradient (Colour (0xff141b27), 0, 0, Colour (0xff080b11), 0, (float) H, false)); g.fillAll();
        { Path h; h.addPolygon ({ 32, 25 }, 6, 13, 0); g.setColour (modeCol[0].withAlpha (0.25f)); g.strokePath (h, PathStrokeType (6)); g.setColour (modeCol[0]); g.strokePath (h, PathStrokeType (2)); h.clear(); h.addPolygon ({ 32, 25 }, 6, 5.5f, 0); g.fillPath (h); g.setColour (Colours::white); g.setFont (font (27, true)); g.drawText ("Osmia", 54, 5, 110, 40, Justification::centredLeft); }
        g.setColour (black); g.fillRoundedRectangle (16, (float) top, (float) W - 32, 400, 6); g.setColour (edge); g.drawRoundedRectangle (16.5f, (float) top + 0.5f, (float) W - 33, 399, 6, 1); g.fillRect (16, 403, W - 32, 1);
        if (page == pgMatrix) { g.setColour (dim); g.setFont (font (15)); g.drawText ("Quelle", 104, top + 12, 200, 22, Justification::left); g.drawText ("Ziel", 340, top + 12, 200, 22, Justification::left); g.drawText (String::fromUTF8 ("St\xc3\xa4rke"), 594, top + 12, 200, 22, Justification::left); g.drawText ("Controller", 834, top + 12, 200, 22, Justification::left); g.drawText (u8 ("dessen St\xc3\xa4rke"), 1024, top + 12, 200, 22, Justification::left); }
        auto& L = pr.live(); auto bar = [&] (float x, float w, float v, Colour c) { for (int k = 0; k < 8; ++k) { const bool on = v * 8 > (float) k + 0.15f; g.setColour (on ? (k == 7 && c == modeCol[2] ? modeCol[3] : c) : edge.withAlpha (0.45f)); g.fillRect (x, 440.0f - (float) k * 4, w, 3.0f); } };
        for (int i = 0; i < kVoices; ++i) bar (28 + (float) i * 11, 8, L.voice[i], modeCol[0]);
        for (int c = 0; c < 2; ++c) bar (212 + (float) c * 13, 10, jlimit (0.0f, 1.0f, 1 + Decibels::gainToDecibels (L.peak[c].load(), -60.0f) / 60), modeCol[2]);
        {   // laufende Ausgangswelle, am Nulldurchgang festgehalten
            const Rectangle<float> r (826, 411, 262, 32); g.setColour (cell.darker (0.4f)); g.fillRect (r); g.setColour (edge); g.drawRect (r, 1); g.setColour (edge.withAlpha (0.6f)); g.fillRect (r.getX(), r.getCentreY(), r.getWidth(), 1.0f);
            const auto h = L.head.load (std::memory_order_acquire); auto at = [&] (uint32 i) { return L.scope[(h - 2048 + i) & 4095].load (std::memory_order_relaxed); }; uint32 t = 0; while (t < 1000 && ! (at (t) <= 0 && at (t + 1) > 0)) ++t; float pk = 0.02f; for (uint32 i = 0; i < 1024; i += 2) pk = jmax (pk, std::abs (at (t + i)));
            Path p; for (int i = 0; i <= 256; ++i) { const float x = r.getX() + 3 + (float) i, y = r.getCentreY() - 0.42f * r.getHeight() * at (t + (uint32) i * 4) / jmax (pk, 0.12f); if (i) p.lineTo (x, y); else p.startNewSubPath (x, y); } View::glow (g, p, modeCol[2], 1.2f);
        }
        g.setColour (dim); g.setFont (font (15)); g.drawText (String (pr.voices.load()) + (pr.main().layerMode() ? " Stimmen" : " von 16 Stimmen"), W - 170, 408, 140, 38, Justification::centredRight);
        if (! g.clipRegionIntersects ({ 0, py, W, ph })) return;
        for (int o = 0; o < kOscs; ++o) box (g, oscX (o), py, 216, ph, "Oscillator " + String (o + 1), modeCol[view.mode (o)]);
        box (g, 682, py, 78, ph, "Osc Mix", cream.withAlpha (0.6f)); box (g, 766, py, 174, ph, "Dual Filter", modeCol[0]); box (g, 946, py, 318, 190, "Envelopes", modeCol[2]); box (g, 946, py + 196, 160, 126, "Digital Former", modeCol[1]); box (g, 1112, py + 196, 152, 126, "LFO", envCol[view.lfoSel]);
        const char* a[] = { "Filter 1", "Filter 2", "Free 2" }; const char* b[] = { "Amp", "Free 1", "Free 3" }; for (int q = 0; q < 3; ++q) { led (g, 958.0f + (float) q * 78, (float) py + 91, q == pair, envCol[envA[q]], a[q]); led (g, 958.0f + (float) q * 78, (float) py + 105, q == pair, envCol[envB[q]], b[q]); }
        for (int l = 0; l < kLfos; ++l) led (g, 1119.0f + (float) l * 24, (float) py + 303, l == view.lfoSel, envCol[l], String (l + 1), 12);
        g.setColour (dim); g.setFont (font (13)); g.drawText (String (def (pDfType).choices[(size_t) view.get (pDfType)]), 948, py + 302, 156, 16, Justification::centred);
    }
};

struct OsmiaEditor : AudioProcessorEditor
{
    Look look; OsmiaProcessor& pr; std::unique_ptr<Panel> panel;
    OsmiaEditor (OsmiaProcessor& p) : AudioProcessorEditor (p), pr (p)
    {
        setLookAndFeel (&look); show (0, pgOsc1); setResizable (true, true); getConstrainer()->setFixedAspectRatio ((double) W / H); setResizeLimits (W * 6 / 10, H * 6 / 10, W * 2, H * 2); setSize (W * 9 / 10, H * 9 / 10);
    }
    ~OsmiaEditor() override { panel.reset(); setLookAndFeel (nullptr); }
    void show (int k, int page)      // jeder Layer hat sein eigenes, gleich gebautes Bedienfeld
    {
        panel.reset(); panel = std::make_unique<Panel> (pr.layer (k)); addAndMakeVisible (*panel); panel->sendLookAndFeelChange(); if (page != pgOsc1) panel->setPage (page); resized();
        panel->switchLayer = [this] (int l) { MessageManager::callAsync ([sp = SafePointer<OsmiaEditor> (this), l] { if (sp && &sp->panel->pr != &sp->pr.layer (l)) { if (sp->pr.layerMode()) sp->pr.keepLayers(); sp->show (l, sp->panel->page == pgSounds ? (int) pgOsc1 : sp->panel->page); } }); };
    }
    void paint (Graphics& g) override { g.fillAll (frame); }
    void resized() override { if (panel) panel->setTransform (AffineTransform::scale ((float) getWidth() / (float) W)); }
};
AudioProcessorEditor* OsmiaProcessor::createEditor() { return new OsmiaEditor (*this); }
