#include "PluginEditor.h"
#include <cmath>

using namespace juce;

static Colour C (uint32 v) { return Colour (v); }

// ---------------------------------------------------------------- LookAndFeel
ArpLnF::ArpLnF()
{
    setColour (PopupMenu::backgroundColourId, C (Pal::box));
    setColour (PopupMenu::textColourId, C (Pal::deep));
    setColour (PopupMenu::highlightedBackgroundColourId, C (Pal::orange));
    setColour (PopupMenu::highlightedTextColourId, C (Pal::deep));
}

void ArpLnF::drawRotarySlider (Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, Slider& s)
{
    const float cx = x + w * 0.5f, cy = y + h * 0.5f, r = jmin (w, h) * 0.5f - 4.0f, ang = a0 + pos * (a1 - a0);
    Path tr;
    tr.addCentredArc (cx, cy, r, r, 0, a0, a1, true);
    g.setColour (C (Pal::track));
    g.strokePath (tr, PathStrokeType (4.0f));
    const bool bi = static_cast<bool> (s.getProperties()["bipolar"]);
    const float from = bi ? (a0 + a1) * 0.5f : a0;
    Path v;
    v.addCentredArc (cx, cy, r, r, 0, jmin (from, ang), jmax (from, ang), true);
    g.setColour (s.isEnabled() ? C (Pal::cyan) : C (Pal::dim));
    g.strokePath (v, PathStrokeType (5.0f));
    g.setColour (s.isEnabled() ? C (Pal::dark) : C (Pal::dim));
    g.drawLine (cx, cy, cx + (r - 2) * std::sin (ang), cy - (r - 2) * std::cos (ang), 3.0f);
}

void ArpLnF::drawLinearSlider (Graphics& g, int x, int y, int w, int h, float, float, float, Slider::SliderStyle, Slider& s)
{
    auto* ns = dynamic_cast<NumSlider*> (&s);
    if (ns == nullptr) return;
    const String text = ns->fmt ? ns->fmt (s.getValue()) : String (s.getValue());
    Rectangle<float> r ((float) x, (float) y, (float) w, (float) h);
    if (ns->kind == "offset")
    {
        g.setColour (C (Pal::orange));
        g.setFont (arpFont (20.f));
        g.drawText (text, r, Justification::centredLeft);
        return;
    }
    const bool en = s.isEnabled();
    g.setColour (en ? C (Pal::box) : C (Pal::box).withAlpha (0.45f));
    g.fillRoundedRectangle (r, 2.f);
    if (ns->kind == "fill")
    {
        const float prop = (float) s.valueToProportionOfLength (s.getValue());
        g.setColour (en ? C (Pal::cyanFill) : C (Pal::dim));
        g.fillRoundedRectangle (r.withWidth (r.getWidth() * prop), 2.f);
    }
    g.setColour (en ? C (Pal::deep) : C (Pal::dim));
    g.setFont (arpFont (18.f));
    g.drawText (text, r, Justification::centred);
}

void ArpLnF::drawComboBox (Graphics& g, int w, int h, bool, int, int, int, int, ComboBox& cb)
{
    const String kind = cb.getProperties()["kind"].toString();
    Rectangle<float> r (0.f, 0.f, (float) w, (float) h);
    const float ax = w - 13.f, ay = h * 0.5f;
    Path tri;
    tri.addTriangle (ax - 5.f, ay - 3.f, ax + 5.f, ay - 3.f, ax, ay + 4.f);
    if (kind == "style")
    {
        g.setColour (C (Pal::orange));
        g.fillRoundedRectangle (r, 2.f);
        g.setColour (C (Pal::dark));
    }
    else if (kind == "groove")
        g.setColour (cb.isEnabled() ? C (Pal::orange) : C (Pal::dim));
    else if (cb.isEnabled())
    {
        g.setColour (C (Pal::box));
        g.fillRoundedRectangle (r, 2.f);
        g.setColour (C (Pal::dark));
    }
    else
    {
        g.setColour (C (Pal::dim));
        g.drawRoundedRectangle (r.reduced (0.5f), 2.f, 1.f);
    }
    g.fillPath (tri);
}

void ArpLnF::positionComboBoxText (ComboBox& cb, Label& l)
{
    const bool groove = cb.getProperties()["kind"].toString() == "groove";
    l.setBounds (groove ? 0 : 8, 0, cb.getWidth() - (groove ? 24 : 26), cb.getHeight());
    l.setFont (getComboBoxFont (cb));
}

void ArpLnF::drawButtonBackground (Graphics& g, Button& b, const Colour&, bool, bool)
{
    auto r = b.getLocalBounds().toFloat().reduced (1.f);
    const String kind = b.getProperties()["kind"].toString();
    const bool on = b.getToggleState();
    if (kind == "hold")
    {
        g.setColour (on ? C (Pal::orange) : C (Pal::dark));
        g.fillRoundedRectangle (r, 2.f);
        g.setColour (C (Pal::orange));
        g.drawRoundedRectangle (r, 2.f, 2.f);
    }
    else if (kind == "power")
    {
        g.setColour (on ? C (Pal::orange) : C (Pal::btn));
        g.fillEllipse (r);
        g.setColour (C (Pal::dark));
        g.drawEllipse (r, 2.f);
    }
    else
    {
        g.setColour ((on ? C (Pal::orange) : C (Pal::btn)).withAlpha (b.isEnabled() ? 1.f : 0.45f));
        g.fillRoundedRectangle (r, 2.f);
        g.setColour (C (Pal::line));
        g.drawRoundedRectangle (r, 2.f, 1.f);
    }
}

void ArpLnF::drawButtonText (Graphics& g, TextButton& b, bool, bool)
{
    const String kind = b.getProperties()["kind"].toString();
    if (kind == "note")
    {
        const float cx = b.getWidth() * 0.5f, cy = b.getHeight() * 0.5f;
        g.setColour (C (Pal::dark));
        g.fillEllipse (cx - 6.f, cy + 1.f, 8.f, 6.5f);
        g.fillRect (cx + 1.2f, cy - 9.f, 1.8f, 12.f);
        Path f;
        f.startNewSubPath (cx + 3.f, cy - 9.f);
        f.quadraticTo (cx + 9.f, cy - 5.f, cx + 7.f, cy);
        g.strokePath (f, PathStrokeType (1.8f));
        return;
    }
    if (kind == "power") return;
    g.setColour (! b.isEnabled() ? C (Pal::dim) : (kind == "hold" && ! b.getToggleState() ? C (Pal::orange) : C (Pal::deep)));
    g.setFont (arpFont (18.f));
    g.drawText (b.getButtonText(), b.getLocalBounds(), Justification::centred);
}

// ---------------------------------------------------------------- Knob
Knob::Knob (RangedAudioParameter& p, const String& lab, std::function<String (double)> f, bool bipolar,
            int diameter, int width, int labelCy, int knobCy, int valueCy)
    : label (lab), fmt (std::move (f)), D (diameter), labelY (labelCy), knobY (knobCy), valueY (valueCy), att (p, slider)
{
    slider.setSliderStyle (Slider::RotaryVerticalDrag);
    slider.setTextBoxStyle (Slider::NoTextBox, true, 0, 0);
    slider.setRotaryParameters (MathConstants<float>::pi * 1.25f, MathConstants<float>::pi * 2.75f, true);
    slider.setMouseDragSensitivity (160);
    slider.getProperties().set ("bipolar", bipolar);
    slider.onValueChange = [this] { repaint(); };
    addAndMakeVisible (slider);
    setSize (width, valueCy + 14);
}

void Knob::resized() { slider.setBounds ((getWidth() - D) / 2, knobY - D / 2, D, D); }

void Knob::paint (Graphics& g)
{
    g.setColour (isEnabled() ? C (Pal::deep) : C (Pal::dim));
    g.setFont (arpFont (18.f));
    g.drawText (label, 0, labelY - 12, getWidth(), 24, Justification::centred);
    g.drawText (fmt (slider.getValue()), 0, valueY - 12, getWidth(), 24, Justification::centred);
}

// ---------------------------------------------------------------- PatternView
void PatternView::paint (Graphics& g)
{
    // Ilustracion fija por estilo (igual que en Ableton). Coordenadas en un espacio de 284 x 130.
    const Colour cy = C (Pal::cyan), bg = C (Pal::dark), ring = Colour (0xff3b3e45);
    g.setColour (bg);
    g.fillRoundedRectangle (getLocalBounds().toFloat(), 5.f);
    g.setColour (ring);
    g.drawRoundedRectangle (getLocalBounds().toFloat().reduced (0.5f), 5.f, 1.f);

    auto lanes = [&] (std::initializer_list<float> ys, float x1, float x2)
    {
        const float dash[] = { 2.5f, 5.5f };
        g.setColour (cy);
        for (float y : ys) g.drawDashedLine (Line<float> (x1, y, x2, y), dash, 2, 2.5f);
    };
    auto die = [&] (float x, float y)
    {
        g.setColour (cy);
        Path d;
        d.startNewSubPath (x + 29.5f, y + 1.f); d.lineTo (x + 56.f, y + 15.f); d.lineTo (x + 56.f, y + 44.f);
        d.lineTo (x + 29.5f, y + 57.f); d.lineTo (x + 3.f, y + 44.f); d.lineTo (x + 3.f, y + 15.f); d.closeSubPath();
        d.startNewSubPath (x + 3.f, y + 15.f); d.lineTo (x + 29.5f, y + 29.f); d.lineTo (x + 56.f, y + 15.f);
        d.startNewSubPath (x + 29.5f, y + 29.f); d.lineTo (x + 29.5f, y + 57.f);
        g.strokePath (d, PathStrokeType (2.f, PathStrokeType::curved));
        const float dots[6][2] = { { 28, 11 }, { 23, 25 }, { 7, 42 }, { 51, 21 }, { 43, 34 }, { 35, 46 } };
        for (auto& p : dots) g.fillEllipse (x + p[0] - 2.2f, y + p[1] - 2.2f, 4.4f, 4.4f);
    };

    const int st = (int) proc.pStyle->load();
    if (st == 13)  // Play Order
    {
        lanes ({ 27.f, 51.f, 75.f, 99.f }, 98.f, 188.f);
        const float b[3][2] = { { 99.6f, 50.2f }, { 127.6f, 27.f }, { 155.6f, 74.2f } };
        for (int i = 0; i < 3; ++i)
        {
            Rectangle<float> r (b[i][0], b[i][1], 30.f, 25.6f);
            g.setColour (bg);   g.fillRect (r);
            g.setColour (cy);   g.drawRect (r, 2.f);
            g.setFont (arpFont (19.f));
            g.drawText (String (i + 1), r, Justification::centred);
        }
    }
    else if (st == 14)  // Chord Trigger
    {
        lanes ({ 27.4f, 51.4f, 75.4f, 99.4f }, 98.f, 189.f);
        const float b[3][2] = { { 100.f, 75.4f }, { 127.2f, 51.4f }, { 155.f, 27.4f } };
        for (auto& p : b)
            for (int k = 0; k < 3; ++k)
            {
                Rectangle<float> r (p[0], p[1] + k * 8.2f, 29.f, 8.2f);
                g.setColour (bg); g.fillRect (r);
                g.setColour (cy); g.drawRect (r, 1.6f);
            }
    }
    else if (st == 15) die (114.5f, 36.f);
    else if (st == 16)
    {
        die (101.5f, 22.f);
        g.setColour (cy);
        g.drawLine (154.f, 89.f, 179.f, 89.f, 2.2f);
        g.drawLine (154.f, 97.f, 179.f, 97.f, 2.2f);
        g.drawLine (171.f, 82.f, 161.f, 105.f, 2.2f);
    }
    else if (st == 17)
    {
        die (101.5f, 22.f);
        g.setColour (cy);
        g.setFont (Font (30.f));
        g.drawText ("1X", Rectangle<float> (140.f, 82.f, 60.f, 28.f), Justification::centred);
    }
    else
    {
        const auto P = ArpData::displayPattern (st);
        const int cnt = (int) P.size();
        const float sp = 96.f / (float) cnt, x0 = 142.f - (cnt - 1) * sp * 0.5f;
        g.setColour (cy);
        for (int j = 0; j < cnt; ++j)
        {
            const float yc = 65.f + (1.5f - (float) P[(size_t) j]) * 22.4f;
            g.drawRect (Rectangle<float> (x0 + j * sp - 4.f, yc - 9.25f, 8.f, 18.5f), 1.6f);
        }
    }

    for (int side = 0; side < 2; ++side)   // flechas de estilo
    {
        const float cx = side ? 258.f : 28.f, cyy = 65.f;
        g.setColour (ring);
        g.drawEllipse (cx - 11.f, cyy - 11.f, 22.f, 22.f, 1.5f);
        Path t;
        if (side) t.addTriangle (cx - 2.f, cyy - 5.f, cx - 2.f, cyy + 5.f, cx + 5.f, cyy);
        else t.addTriangle (cx + 2.f, cyy - 5.f, cx + 2.f, cyy + 5.f, cx - 5.f, cyy);
        g.setColour (cy);
        g.fillPath (t);
    }
}

void PatternView::mouseDown (const MouseEvent& e)
{
    const float cy = getHeight() * 0.5f;
    if (e.position.getDistanceFrom (Point<float> (28.f, cy)) < 15.f) { if (onNav) onNav (-1); }
    else if (e.position.getDistanceFrom (Point<float> (258.f, cy)) < 15.f) { if (onNav) onNav (1); }
}

// ---------------------------------------------------------------- ExportButton
void ExportButton::mouseDrag (const MouseEvent& e)
{
    if (started || e.getDistanceFromDragStart() < 6) return;
    started = true;
    auto f = File::getSpecialLocation (File::tempDirectory).getChildFile ("Arpeggiator").getChildFile ("Arpeggiator.mid");
    f.getParentDirectory().createDirectory();
    if (proc.exportMidi (f))
        DragAndDropContainer::performExternalDragDropOfFiles (StringArray (f.getFullPathName()), false, this);
}

// ---------------------------------------------------------------- Panel
Panel::Panel (ArpProcessor& p) : proc (p), pv (p), bExport (p)
{
    setLookAndFeel (&lnf);
    setSize (728, 376);
    auto& A = proc.apvts;
    auto prm = [&] (const char* id) -> RangedAudioParameter& { return *A.getParameter (id); };

    auto combo = [this] (ComboBox& cb, const StringArray& items, const char* kind, uint32 col, Rectangle<int> b)
    {
        cb.addItemList (items, 1);
        cb.getProperties().set ("kind", kind);
        cb.setColour (ComboBox::textColourId, C (col));
        cb.setBounds (b);
        addAndMakeVisible (cb);
    };
    combo (cStyle, ArpData::styleNames(), "style", Pal::dark, { 82, 54, 222, 24 });
    combo (cGroove, ArpData::grooveNames(), "groove", Pal::orange, { 314, 190, 130, 24 });
    combo (cRetrig, StringArray { "Off", "Note", "Beat" }, "light", Pal::deep, { 469, 66, 113, 24 });
    combo (cRoot, ArpData::keyNames(), "light", Pal::deep, { 469, 339, 77, 27 });
    combo (cScale, ArpData::scaleNames(), "light", Pal::deep, { 559, 339, 158, 27 });
    aStyle = std::make_unique<ComboBoxParameterAttachment> (prm ("style"), cStyle);
    aGroove = std::make_unique<ComboBoxParameterAttachment> (prm ("groove"), cGroove);
    aRetrig = std::make_unique<ComboBoxParameterAttachment> (prm ("retrig"), cRetrig);
    aRoot = std::make_unique<ComboBoxParameterAttachment> (prm ("key"), cRoot);
    aScale = std::make_unique<ComboBoxParameterAttachment> (prm ("scale"), cScale);
    cScale.onChange = [this] { repaint(); };

    auto button = [this] (TextButton& b, const char* kind, bool toggles, Rectangle<int> r)
    {
        b.getProperties().set ("kind", kind);
        b.setClickingTogglesState (toggles);
        b.setBounds (r);
        addAndMakeVisible (b);
    };
    bPower.setButtonText ("");
    bNote.setButtonText ("");
    bMs.setButtonText ("ms");
    bHold.setButtonText ("Hold");
    bVelOn.setButtonText ("On");
    bVelRet.setButtonText ("Retrigger");
    button (bPower, "power", true, { 6, 5, 24, 24 });
    button (bHold, "hold", true, { 316, 54, 121, 24 });
    button (bMs, "btn", false, { 14, 277, 34, 22 });
    button (bNote, "note", false, { 14, 309, 34, 23 });
    button (bVelOn, "btn", true, { 605, 66, 112, 25 });
    button (bVelRet, "btn", true, { 605, 232, 112, 23 });
    aPower = std::make_unique<ButtonParameterAttachment> (prm ("power"), bPower);
    aHold = std::make_unique<ButtonParameterAttachment> (prm ("hold"), bHold);
    aVelOn = std::make_unique<ButtonParameterAttachment> (prm ("velOn"), bVelOn);
    aVelRet = std::make_unique<ButtonParameterAttachment> (prm ("velRet"), bVelRet);

    aSync = std::make_unique<ParameterAttachment> (prm ("sync"), [this] (float v)
    {
        bNote.setToggleState (v > 0.5f, dontSendNotification);
        bMs.setToggleState (v < 0.5f, dontSendNotification);
    });
    aSync->sendInitialUpdate();
    auto setSync = [this] (float v) { aSync->beginGesture(); aSync->setValueAsPartOfGesture (v); aSync->endGesture(); };
    bNote.onClick = [setSync] { setSync (1.f); };
    bMs.onClick = [setSync] { setSync (0.f); };

    auto num = [this] (NumSlider& s, const char* kind, Slider::SliderStyle st, std::function<String (double)> f, Rectangle<int> b)
    {
        s.setSliderStyle (st);
        s.setTextBoxStyle (Slider::NoTextBox, true, 0, 0);
        s.setSliderSnapsToMousePosition (false);
        s.setMouseDragSensitivity (120);
        s.kind = kind;
        s.fmt = std::move (f);
        s.setBounds (b);
        addAndMakeVisible (s);
    };
    aOff = std::make_unique<SliderParameterAttachment> (prm ("offset"), sOff);
    aRep = std::make_unique<SliderParameterAttachment> (prm ("repeats"), sRep);
    aDec = std::make_unique<SliderParameterAttachment> (prm ("decay"), sDec);
    aTgt = std::make_unique<SliderParameterAttachment> (prm ("target"), sTgt);
    num (sOff, "offset", Slider::LinearBarVertical, [] (double v) { return String ((int) v); }, { 314, 118, 70, 26 });
    num (sRep, "fill", Slider::LinearBarVertical, [] (double v) { return v < 0.5 ? String (CharPointer_UTF8 ("\xe2\x88\x9e")) : String ((int) v); }, { 469, 272, 112, 26 });
    num (sDec, "fill", Slider::LinearBar, [] (double v) { return v < 1.0 ? (v < 0.1 ? String (v * 1000.0, 1) : String (roundToInt (v * 1000))) + " ms" : String (v, v < 10.0 ? 2 : 1) + " s"; }, { 605, 129, 112, 26 });
    num (sTgt, "fill", Slider::LinearBar, [] (double v) { return String ((int) v); }, { 605, 194, 112, 26 });

    auto add = [this] (std::unique_ptr<Knob>& k, int cx, int topY, Rectangle<int> unused) { (void) unused; addAndMakeVisible (*k); k->setTopLeftPosition (cx - k->getWidth() / 2, topY); };
    auto sgn = [] (int v) { return String (v > 0 ? "+" : "") + String (v); };
    kRate = std::make_unique<Knob> (prm ("rate"), "Rate", [] (double v) { return String (ArpData::rateNames()[jlimit (0, 13, (int) v)]); }, false, 76, 104, 12, 60, 110);
    kRateMs = std::make_unique<Knob> (prm ("rateMs"), "Rate", [] (double v) { return v >= 999.5 ? String ("1.00 s") : (v < 100.0 ? String (v, 1) + " ms" : String (roundToInt (v)) + " ms"); }, false, 76, 104, 12, 60, 110);
    kDist = std::make_unique<Knob> (prm ("dist"), "Distance", [this, sgn] (double v) { return sgn ((int) v) + (proc.pScale->load() < 0.5f ? " st" : " deg"); }, true, 78, 110, 12, 60, 110);
    kSteps = std::make_unique<Knob> (prm ("steps"), "Steps", [] (double v) { return String ((int) v); }, false, 52, 76, 12, 49, 82);
    kGate = std::make_unique<Knob> (prm ("gate"), "Gate", [] (double v) { return String ((int) v) + " %"; }, false, 52, 76, 12, 49, 82);
    kInt = std::make_unique<Knob> (prm ("retInt"), "Interval", [] (double v) { return String (ArpData::retNames()[jlimit (0, 10, (int) v)]); }, false, 52, 84, 12, 49, 82);
    add (kRate, 117, 240, {}); add (kRateMs, 117, 240, {}); add (kDist, 222, 240, {});
    add (kSteps, 316, 254, {}); add (kGate, 399, 254, {}); add (kInt, 526, 106, {});
    kRateMs->setVisible (false);

    pv.setBounds (18, 88, 284, 130);
    bExport.setBounds (702, 5, 24, 24);
    addAndMakeVisible (bExport);
    pv.onNav = [this] (int dir)
    {
        const int n = ArpData::styleNames().size();
        const int cur = (int) proc.pStyle->load();
        cStyle.setSelectedItemIndex (((cur + dir) % n + n) % n, sendNotificationSync);
    };
    addAndMakeVisible (pv);
    cStyle.onChange = [this] { pv.repaint(); };

    lastRetrig = proc.retrigCount.load();
    startTimerHz (30);
}

void Panel::timerCallback()
{
    const int c = proc.retrigCount.load();
    const uint32 now = Time::getMillisecondCounter();
    if (c != lastRetrig) { lastRetrig = c; ledOn = true; ledUntil = now + 120; repaint (561, 42, 24, 24); }
    else if (ledOn && now > ledUntil) { ledOn = false; repaint (561, 42, 24, 24); }

    const bool sync = proc.pSync->load() > 0.5f;
    if (kRate->isVisible() != sync) { kRate->setVisible (sync); kRateMs->setVisible (! sync); }
    const bool chroma = proc.pScale->load() < 0.5f;
    if (cRoot.isEnabled() == chroma)
    {
        cRoot.setEnabled (! chroma);
        cRoot.setColour (ComboBox::textColourId, C (chroma ? Pal::dim : Pal::deep));
        cRoot.repaint();
    }
    const bool beat = (int) proc.pRetrig->load() == 2;
    if (kInt->isEnabled() != beat) { kInt->setEnabled (beat); kInt->repaint(); }
    const bool vel = proc.pVelOn->load() > 0.5f;
    if (sDec.isEnabled() != vel) { sDec.setEnabled (vel); sTgt.setEnabled (vel); bVelRet.setEnabled (vel); repaint(); }
    if (cGroove.isEnabled() != sync)
    {
        cGroove.setEnabled (sync);
        cGroove.setColour (ComboBox::textColourId, C (sync ? Pal::orange : Pal::dim));
        cGroove.repaint();
    }
    kDist->repaint();
    pv.repaint();
}

void Panel::paint (Graphics& g)
{
    g.fillAll (C (Pal::bg));
    g.setColour (C (Pal::head));
    g.fillRect (0, 0, 728, 35);

    // header
    g.setColour (C (Pal::dark));
    g.drawEllipse (38.f, 5.f, 24.f, 24.f, 2.f);
    Path play;
    play.addTriangle (46.f, 11.f, 46.f, 23.f, 56.f, 17.f);
    g.fillPath (play);
    g.setFont (arpFont (22.f));
    g.drawText ("Arpeggiator", 72, 4, 300, 26, Justification::centredLeft);
    g.drawRoundedRectangle (632.f, 5.f, 28.f, 24.f, 3.f, 2.f);
    g.setFont (arpFont (15.f));
    g.drawText ("b#", 632, 5, 28, 24, Justification::centred);
    g.drawEllipse (669.f, 5.f, 24.f, 24.f, 2.f);
    Path arc;
    arc.addCentredArc (681.f, 17.f, 6.f, 6.f, 0, 0.5f, 3.4f, true);
    g.strokePath (arc, PathStrokeType (2.f));
    g.drawRoundedRectangle (702.f, 5.f, 24.f, 24.f, 3.f, 2.f);
    g.fillRect (707.f, 9.f, 14.f, 6.f);
    g.drawRect (708.f, 19.f, 12.f, 7.f, 2.f);

    // dark display panel
    g.setColour (C (Pal::dark));
    g.fillRoundedRectangle (8.f, 42.f, 440.f, 186.f, 8.f);
    g.setFont (arpFont (19.f));
    g.setColour (C (Pal::label));
    g.drawText ("Style", 20, 56, 60, 20, Justification::centredLeft);
    g.setColour (C (Pal::bg));
    g.drawText ("Offset", 314, 94, 100, 20, Justification::centredLeft);
    g.drawText ("Groove", 314, 166, 100, 20, Justification::centredLeft);

    // dividers and dashes
    g.setColour (C (Pal::line));
    g.fillRect (458, 42, 1, 264);
    g.fillRect (593, 42, 1, 264);
    g.fillRect (459, 310, 269, 1);
    g.fillRect (57, 303, 15, 2);
    g.fillRect (268, 303, 17, 2);

    // right column
    g.setColour (C (Pal::deep));
    g.setFont (arpFont (19.f));
    g.drawText ("Retrigger", 470, 43, 100, 20, Justification::centredLeft);
    g.drawText ("Repeats", 470, 250, 100, 20, Justification::centredLeft);
    g.drawText ("Velocity", 605, 43, 100, 20, Justification::centredLeft);
    g.drawText ("Decay", 605, 108, 100, 20, Justification::centredLeft);
    g.drawText ("Target", 605, 172, 100, 20, Justification::centredLeft);
    g.drawText ("Root", 470, 317, 80, 20, Justification::centredLeft);
    g.drawText ("Scale", 559, 317, 80, 20, Justification::centredLeft);
    g.setColour (ledOn ? C (Pal::orange) : C (Pal::line));
    g.fillEllipse (567.f, 48.f, 12.f, 12.f);
}

// ---------------------------------------------------------------- Editor
ArpEditor::ArpEditor (ArpProcessor& p) : AudioProcessorEditor (&p), panel (p)
{
    addAndMakeVisible (panel);
    setResizeLimits (364, 188, 1456, 752);
    getConstrainer()->setFixedAspectRatio (728.0 / 376.0);
    setResizable (true, false);
    setSize (546, 282);
}

void ArpEditor::resized()
{
    panel.setBounds (0, 0, 728, 376);
    panel.setTransform (AffineTransform::scale (getWidth() / 728.0f));
}
