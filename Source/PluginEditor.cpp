#include "PluginEditor.h"

namespace
{
const juce::Colour kBg       (0xff1c1a18);
const juce::Colour kSection  (0xff272320);
const juce::Colour kOutline  (0xff3d3730);
const juce::Colour kCream    (0xffe8dcc0);
const juce::Colour kDim      (0xff8c8271);

const juce::Colour cVco    (0xffd9d3c4);
const juce::Colour cVcf    (0xffc8462e);
const juce::Colour cEg     (0xff3d7fbf);
const juce::Colour cVca    (0xffe0a526);
const juce::Colour cTouch  (0xff6aa56a);
const juce::Colour cSub    (0xff9a9a9a);
const juce::Colour cRing   (0xffb05ab0);
const juce::Colour cChorus (0xff3fa3a3);
const juce::Colour cPerf   (0xffd07a30);
const juce::Colour cMaster (0xffe8dcc0);

juce::Font font (float h, bool bold = true)
{
    juce::Font f (juce::FontOptions().withHeight (h));
    return bold ? f.boldened() : f;
}

juce::StringArray uiChoiceLabels (const juce::String& id, const juce::StringArray& fallback)
{
    if (id == "lfoWave")   return { "SIN", "SAW+", "SAW-", "SQR", "S&H" };
    if (id == "glideMode") return { "PORT", "GLIS" };
    return fallback;
}
} // namespace

//==============================================================================
DDLook::DDLook()
{
    setColour (juce::BubbleComponent::backgroundColourId, juce::Colour (0xf0101010));
    setColour (juce::BubbleComponent::outlineColourId, kOutline);
    setColour (juce::TooltipWindow::textColourId, kCream);
    setColour (juce::ComboBox::backgroundColourId, kSection);
    setColour (juce::ComboBox::outlineColourId, kOutline);
    setColour (juce::ComboBox::textColourId, kCream);
    setColour (juce::ComboBox::arrowColourId, kCream);
    setColour (juce::PopupMenu::backgroundColourId, kSection);
    setColour (juce::PopupMenu::textColourId, kCream);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, cVca.darker (0.3f));
    setColour (juce::TextButton::buttonColourId, kSection);
    setColour (juce::TextButton::textColourOffId, kCream);
    setColour (juce::TextButton::textColourOnId, juce::Colours::black);
}

void DDLook::drawLinearSlider (juce::Graphics& g, int x, int y, int w, int h, float sliderPos, float, float,
                               juce::Slider::SliderStyle, juce::Slider& s)
{
    const float cx = (float) x + (float) w * 0.5f;
    const float top = (float) y + 6.0f, bottom = (float) (y + h) - 6.0f;

    // scale ticks
    g.setColour (kDim.withAlpha (0.5f));
    for (int i = 0; i <= 10; ++i)
    {
        const float ty = top + (bottom - top) * (float) i / 10.0f;
        const float len = (i % 5 == 0) ? 7.0f : 4.0f;
        g.drawLine (cx - 9.0f - len, ty, cx - 9.0f, ty, 1.0f);
        g.drawLine (cx + 9.0f, ty, cx + 9.0f + len, ty, 1.0f);
    }

    // slot
    g.setColour (juce::Colours::black);
    g.fillRoundedRectangle (cx - 2.5f, top - 4.0f, 5.0f, bottom - top + 8.0f, 2.5f);

    // cap
    const auto capCol = s.findColour (juce::Slider::thumbColourId);
    const float cw = juce::jmin ((float) w - 8.0f, 26.0f), ch = 15.0f;
    juce::Rectangle<float> cap (cx - cw * 0.5f, sliderPos - ch * 0.5f, cw, ch);
    g.setColour (juce::Colours::black.withAlpha (0.45f));
    g.fillRoundedRectangle (cap.translated (1.5f, 2.0f), 2.0f);
    g.setGradientFill (juce::ColourGradient (capCol.brighter (0.25f), cap.getX(), cap.getY(),
                                             capCol.darker (0.35f), cap.getX(), cap.getBottom(), false));
    g.fillRoundedRectangle (cap, 2.0f);
    g.setColour (juce::Colours::black.withAlpha (0.7f));
    g.drawLine (cap.getX() + 3.0f, cap.getCentreY(), cap.getRight() - 3.0f, cap.getCentreY(), 1.5f);
}

void DDLook::drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool highlighted, bool)
{
    const auto col = b.findColour (juce::ToggleButton::tickColourId);
    auto r = b.getLocalBounds().toFloat().reduced (2.0f);
    const bool on = b.getToggleState();
    g.setColour (juce::Colours::black);
    g.fillRoundedRectangle (r, 3.0f);
    auto inner = r.reduced (3.0f);
    g.setColour (on ? col : col.withAlpha (highlighted ? 0.22f : 0.12f));
    g.fillRoundedRectangle (inner, 2.0f);
    if (on)
    {
        g.setColour (col.withAlpha (0.35f));
        g.drawRoundedRectangle (r.expanded (1.0f), 4.0f, 2.0f);
    }
}

void DDLook::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool highlighted, bool down)
{
    auto r = b.getLocalBounds().toFloat().reduced (0.5f);
    const bool on = b.getToggleState();
    const auto onCol = b.findColour (juce::TextButton::buttonOnColourId);
    g.setColour (on ? onCol : (down ? kOutline : (highlighted ? kOutline.brighter (0.1f) : juce::Colour (0xff15130f))));
    g.fillRoundedRectangle (r, 2.5f);
    g.setColour (kOutline);
    g.drawRoundedRectangle (r, 2.5f, 1.0f);
}

juce::Font DDLook::getTextButtonFont (juce::TextButton&, int h) { return font (juce::jmin (11.0f, (float) h * 0.62f)); }

//==============================================================================
ChoiceColumn::ChoiceColumn (juce::RangedAudioParameter& p, const juce::StringArray& labels, juce::Colour colour)
    : attachment (p, [this] (float v) { setIndex ((int) std::lround (v)); }, nullptr)
{
    for (int i = 0; i < labels.size(); ++i)
    {
        auto* b = buttons.add (new juce::TextButton (labels[i]));
        b->setColour (juce::TextButton::buttonOnColourId, colour);
        b->onClick = [this, i] { attachment.setValueAsCompleteGesture ((float) i); };
        addAndMakeVisible (b);
    }
    attachment.sendInitialUpdate();
}

void ChoiceColumn::setIndex (int idx)
{
    for (int i = 0; i < buttons.size(); ++i) buttons[i]->setToggleState (i == idx, juce::dontSendNotification);
}

void ChoiceColumn::resized()
{
    const int n = buttons.size();
    const int bh = juce::jmin (20, (getHeight() - 4) / juce::jmax (1, n) - 3);
    const int total = n * (bh + 3);
    int y = (getHeight() - total) / 2;
    for (auto* b : buttons) { b->setBounds (1, y, getWidth() - 2, bh); y += bh + 3; }
}

//==============================================================================
Panel::Panel (DustDreamProcessor& p) : proc (p), infos (ddp::allInfos())
{
    setSize (W, H);

    auto chan = [] (int c)
    {
        const juce::String px = "c" + juce::String (c) + "_";
        return std::vector<SectionDef> {
            { "VCO",        cVco,   { px + "feet", px + "pw", px + "pwmDepth", px + "pwmRate", px + "saw", px + "square", px + "noise", px + "sine" } },
            { "VCF",        cVcf,   { px + "hpf", px + "hpfRes", px + "lpf", px + "lpfRes" } },
            { "FILTER EG",  cEg,    { px + "egIL", px + "egA", px + "egAL", px + "egD", px + "egR", px + "egRL" } },
            { "VCA",        cVca,   { px + "ampA", px + "ampD", px + "ampS", px + "ampR", px + "level" } },
            { "TOUCH",      cTouch, { px + "velBril", px + "velLevel", px + "atBril", px + "atLevel" } },
        };
    };

    buildRow ("I",  62, 226, chan (1));
    buildRow ("II", 296, 226, chan (2));
    buildRow ("",   530, 222, {
        { "SUB OSC",   cSub,    { "lfoWave", "lfoRate", "lfoVco", "lfoVcf", "lfoVca" } },
        { "RING MOD",  cRing,   { "ringOn", "ringSpeed", "ringDepth", "ringA", "ringD" } },
        { "CHORUS",    cChorus, { "chorusOn", "chorusSpeed", "chorusDepth" } },
        { "PERFORM",   cPerf,   { "porta", "glideMode", "bendRange", "atPitch", "keyTrack" } },
        { "MASTER",    cMaster, { "coarse", "fine", "detune", "mix", "brilliance", "resonance", "drift", "volume" } },
    });

    // preset selector
    for (int i = 0; i < (int) proc.presets.size(); ++i) presetBox.addItem (proc.presets[(size_t) i].name, i + 1);
    presetBox.onChange = [this]
    {
        const int idx = presetBox.getSelectedId() - 1;
        if (idx >= 0 && idx != proc.getCurrentProgram()) proc.setCurrentProgram (idx);
    };
    prevButton.onClick = [this]
    {
        const int n = proc.getNumPrograms();
        proc.setCurrentProgram ((proc.getCurrentProgram() + n - 1) % n);
        refreshPresetBox();
    };
    nextButton.onClick = [this]
    {
        proc.setCurrentProgram ((proc.getCurrentProgram() + 1) % proc.getNumPrograms());
        refreshPresetBox();
    };
    for (auto* c : { (juce::Component*) &presetBox, (juce::Component*) &prevButton, (juce::Component*) &nextButton })
        addAndMakeVisible (c);
    presetBox.setBounds (W - 300, 14, 220, 30);
    prevButton.setBounds (W - 74, 14, 30, 30);
    nextButton.setBounds (W - 40, 14, 30, 30);
    refreshPresetBox();
}

void Panel::refreshPresetBox()
{
    presetBox.setSelectedId (proc.getCurrentProgram() + 1, juce::dontSendNotification);
}

void Panel::buildRow (const juce::String& badge, int y, int h, const std::vector<SectionDef>& sections)
{
    constexpr int left = 40, right = 10, pad = 7, gap = 8, titleH = 24, labelH = 18;
    int slots = 0;
    for (auto& s : sections) slots += (int) s.ids.size();
    const int nSec = (int) sections.size();
    const float slotW = (float) (W - left - right - nSec * 2 * pad - (nSec - 1) * gap) / (float) slots;

    if (badge.isNotEmpty()) badges.push_back ({ badge, { 8, y, 26, h } });

    float x = (float) left;
    for (auto& s : sections)
    {
        const int secW = (int) std::round (slotW * (float) s.ids.size()) + 2 * pad;
        boxes.push_back ({ s.title, s.colour, { (int) x, y, secW, h } });
        float sx = x + (float) pad;
        for (auto& id : s.ids)
        {
            juce::Rectangle<int> slot ((int) sx, y + titleH, (int) slotW, h - titleH - labelH);
            addControl (id, s.colour, slot);
            controls.back()->labelArea = { (int) sx - 2, y + h - labelH - 2, (int) slotW + 4, labelH };
            sx += slotW;
        }
        x += (float) (secW + gap);
    }
}

void Panel::addControl (const juce::String& id, juce::Colour colour, juce::Rectangle<int> slot)
{
    const auto* info = ddp::findInfo (infos, id);
    jassert (info != nullptr);
    auto c = std::make_unique<Control>();
    c->label = info->label;

    if (info->kind == ddp::Kind::Float)
    {
        c->slider = std::make_unique<juce::Slider> (juce::Slider::LinearVertical, juce::Slider::NoTextBox);
        c->slider->setColour (juce::Slider::thumbColourId, colour);
        c->slider->setPopupDisplayEnabled (true, true, this);
        c->slider->setTooltip (info->name);
        c->sAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, id, *c->slider);
        c->slider->setDoubleClickReturnValue (true, info->def);
        c->slider->setBounds (slot);
        addAndMakeVisible (*c->slider);
    }
    else if (info->kind == ddp::Kind::Bool)
    {
        c->toggle = std::make_unique<juce::ToggleButton>();
        c->toggle->setColour (juce::ToggleButton::tickColourId, colour);
        c->toggle->setTooltip (info->name);
        c->bAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, id, *c->toggle);
        c->toggle->setBounds (slot.withSizeKeepingCentre (juce::jmin (slot.getWidth() - 6, 32), 32));
        addAndMakeVisible (*c->toggle);
    }
    else
    {
        auto* param = proc.apvts.getParameter (id);
        c->choice = std::make_unique<ChoiceColumn> (*param, uiChoiceLabels (id, info->choices), colour);
        c->choice->setBounds (slot.reduced (2, 0));
        addAndMakeVisible (*c->choice);
    }
    controls.push_back (std::move (c));
}

void Panel::paint (juce::Graphics& g)
{
    g.fillAll (kBg);

    // subtle wood-ish end strips, like the CS-80's cheeks
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff3a2616), 0, 0, juce::Colour (0xff22160c), 0, (float) H, false));
    g.fillRect (0, 0, W, 54);

    // header
    g.setColour (kCream);
    g.setFont (font (28.0f));
    g.drawText ("DUST DREAM", 22, 8, 400, 34, juce::Justification::centredLeft);
    g.setColour (kDim);
    g.setFont (font (12.0f, false));
    g.drawText ("POLYPHONIC SYNTHESIZER  -  8 VOICES  x  2 CHANNELS", 240, 18, 500, 20, juce::Justification::centredLeft);

    for (auto& b : boxes)
    {
        const auto r = b.area.toFloat();
        g.setColour (kSection);
        g.fillRoundedRectangle (r, 5.0f);
        g.setColour (kOutline);
        g.drawRoundedRectangle (r.reduced (0.5f), 5.0f, 1.0f);
        g.setColour (b.colour);
        g.fillRect (r.getX() + 8.0f, r.getY() + 19.0f, r.getWidth() - 16.0f, 2.0f);
        g.setColour (kCream);
        g.setFont (font (12.5f));
        g.drawText (b.title, b.area.withHeight (20), juce::Justification::centred);
    }

    for (auto& b : badges)
    {
        g.setColour (juce::Colour (0xff2e2924));
        g.fillRoundedRectangle (b.area.toFloat(), 4.0f);
        g.setColour (kCream);
        g.setFont (font (16.0f));
        g.drawText (b.text, b.area, juce::Justification::centred);
    }

    g.setColour (kCream.withAlpha (0.85f));
    g.setFont (font (10.0f));
    for (auto& c : controls)
        g.drawFittedText (c->label, c->labelArea, juce::Justification::centred, 1, 0.8f);
}

//==============================================================================
DustDreamEditor::DustDreamEditor (DustDreamProcessor& p)
    : AudioProcessorEditor (&p), panel (p)
{
    setLookAndFeel (&look);
    addAndMakeVisible (panel);

    setResizable (true, true);
    setResizeLimits (Panel::W / 2, Panel::H / 2, Panel::W * 2, Panel::H * 2);
    if (auto* c = getConstrainer()) c->setFixedAspectRatio ((double) Panel::W / (double) Panel::H);
    setSize (Panel::W, Panel::H);
    startTimerHz (4);
}

DustDreamEditor::~DustDreamEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void DustDreamEditor::resized()
{
    const float s = (float) getWidth() / (float) Panel::W;
    panel.setTransform (juce::AffineTransform::scale (s));
    panel.setBounds (0, 0, Panel::W, Panel::H);
}
