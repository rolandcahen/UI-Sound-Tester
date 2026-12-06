#include "PluginEditor.h"

using namespace bn;

namespace
{
    juce::String T (const char* utf8) { return juce::String::fromUTF8 (utf8); }

    const juce::Colour bg       { 0xff15181d };
    const juce::Colour panel    { 0xff1d2128 };
    const juce::Colour gridLine { 0xff2c323b };
    const juce::Colour accent   { 0xff3fd0a0 };
    const juce::Colour textCol  { 0xffd8dde4 };

    juce::Colour sourceColour (int i)
    {
        return juce::Colour::fromHSV (std::fmod (0.47f + 0.137f * (float) i, 1.0f), 0.55f, 0.95f, 1.0f);
    }

    float wrap (float a)
    {
        a = std::fmod (a + 180.0f, 360.0f);
        if (a < 0.0f) a += 360.0f;
        return a - 180.0f;
    }

    float meterValue (float g)
    {
        return juce::jlimit (0.0f, 1.0f, juce::jmap (juce::Decibels::gainToDecibels (g, -60.0f), -60.0f, 0.0f, 0.0f, 1.0f));
    }
}

//==============================================================================
SpaceView::SpaceView (BinauraliserProcessor& p) : proc (p) {}

float SpaceView::radius() const
{
    return (float) juce::jmin (getWidth(), getHeight()) * 0.5f - 22.0f;
}

juce::Point<float> SpaceView::toScreen (float az, float el) const
{
    const auto c = getLocalBounds().toFloat().getCentre();
    const float r = radius() * (90.0f - el) / 180.0f;
    const float a = juce::degreesToRadians (az);
    return { c.x - r * std::sin (a), c.y - r * std::cos (a) };
}

void SpaceView::fromScreen (juce::Point<float> p, float& az, float& el) const
{
    const auto c = getLocalBounds().toFloat().getCentre();
    const float dx = p.x - c.x, dy = p.y - c.y;
    const float r = std::sqrt (dx * dx + dy * dy);
    az = juce::radiansToDegrees (std::atan2 (-dx, -dy));
    el = juce::jlimit (-90.0f, 90.0f, 90.0f - 180.0f * r / juce::jmax (1.0f, radius()));
}

int SpaceView::hitSource (juce::Point<float> p) const
{
    const float rot = proc.apvts.getRawParameterValue (ParamID::rotation)->load();
    int best = -1;
    float bestD = 16.0f;
    for (int i = proc.getNumSources() - 1; i >= 0; --i)
    {
        const float az = proc.apvts.getRawParameterValue (ParamID::az (i))->load() + rot;
        const float el = proc.apvts.getRawParameterValue (ParamID::el (i))->load();
        const float d = toScreen (az, el).getDistanceFrom (p);
        if (d < bestD) { bestD = d; best = i; }
    }
    return best;
}

void SpaceView::paint (juce::Graphics& g)
{
    const auto c = getLocalBounds().toFloat().getCentre();
    const float R = radius();

    g.setColour (panel);
    g.fillEllipse (juce::Rectangle<float> (2 * R, 2 * R).withCentre (c));

    // Anneaux d'élévation : +60, +30, 0 (horizon), -30, -60, -90
    for (int e = 60; e >= -90; e -= 30)
    {
        const float r = R * (90.0f - (float) e) / 180.0f;
        g.setColour (e == 0 ? accent.withAlpha (0.55f) : gridLine);
        g.drawEllipse (juce::Rectangle<float> (2 * r, 2 * r).withCentre (c), e == 0 ? 2.0f : 1.0f);
    }
    // Rayons tous les 30°
    g.setColour (gridLine);
    for (int a = 0; a < 360; a += 30)
        g.drawLine (juce::Line<float> (c, toScreen ((float) a, -90.0f)), a % 90 == 0 ? 1.2f : 0.6f);

    g.setColour (textCol.withAlpha (0.6f));
    g.setFont (juce::FontOptions (12.0f, juce::Font::bold));
    g.drawText ("AVANT", juce::Rectangle<float> (80, 14).withCentre ({ c.x, c.y - R - 11.0f }), juce::Justification::centred);
    g.drawText (T ("ARRI\xc3\x88RE"), juce::Rectangle<float> (80, 14).withCentre ({ c.x, c.y + R + 11.0f }), juce::Justification::centred);
    g.drawText ("G", juce::Rectangle<float> (16, 14).withCentre ({ c.x - R - 11.0f, c.y }), juce::Justification::centred);
    g.drawText ("D", juce::Rectangle<float> (16, 14).withCentre ({ c.x + R + 11.0f, c.y }), juce::Justification::centred);
    g.setFont (juce::FontOptions (10.0f));
    g.setColour (textCol.withAlpha (0.4f));
    const float rh = R * 0.5f;
    g.drawText ("horizon", juce::Rectangle<float> (60, 12).withCentre ({ c.x + rh * 0.72f + 22.0f, c.y - rh * 0.72f - 6.0f }), juce::Justification::centred);

    // Tête de l'auditeur
    {
        const float hr = R * 0.07f;
        g.setColour (textCol.withAlpha (0.8f));
        juce::Path nose;
        nose.addTriangle (c.x - hr * 0.35f, c.y - hr * 0.85f, c.x + hr * 0.35f, c.y - hr * 0.85f, c.x, c.y - hr * 1.45f);
        g.fillPath (nose);
        g.fillEllipse (juce::Rectangle<float> (hr * 0.5f, hr * 0.9f).withCentre ({ c.x - hr, c.y }));
        g.fillEllipse (juce::Rectangle<float> (hr * 0.5f, hr * 0.9f).withCentre ({ c.x + hr, c.y }));
        g.setColour (bg);
        g.fillEllipse (juce::Rectangle<float> (2 * hr, 2 * hr).withCentre (c));
        g.setColour (textCol.withAlpha (0.8f));
        g.drawEllipse (juce::Rectangle<float> (2 * hr, 2 * hr).withCentre (c), 1.5f);
    }

    // Sources (position entendue = position + rotation de scène)
    const float rot = proc.apvts.getRawParameterValue (ParamID::rotation)->load();
    const int n = proc.getNumSources();
    for (int i = 0; i < n; ++i)
    {
        const float az = proc.apvts.getRawParameterValue (ParamID::az (i))->load() + rot;
        const float el = proc.apvts.getRawParameterValue (ParamID::el (i))->load();
        const float gainDb = proc.apvts.getRawParameterValue (ParamID::gain (i))->load();
        const auto p = toScreen (az, el);
        const auto col = sourceColour (i).withMultipliedAlpha (gainDb <= -60.0f ? 0.35f : 1.0f);

        const float lv = meterValue (levels[(size_t) i]);
        if (lv > 0.0f)
        {
            g.setColour (col.withAlpha (0.25f));
            g.fillEllipse (juce::Rectangle<float> (2.0f * (11.0f + 12.0f * lv), 2.0f * (11.0f + 12.0f * lv)).withCentre (p));
        }

        // Petit trait vers l'horizon pour les sources en élévation
        if (std::abs (el) > 0.5f)
        {
            g.setColour (col.withAlpha (0.5f));
            g.drawLine (juce::Line<float> (p, toScreen (az, 0.0f)), 1.0f);
        }

        g.setColour (col);
        g.fillEllipse (juce::Rectangle<float> (22.0f, 22.0f).withCentre (p));
        if (i == selected || i == dragging)
        {
            g.setColour (juce::Colours::white);
            g.drawEllipse (juce::Rectangle<float> (25.0f, 25.0f).withCentre (p), 2.0f);
        }
        g.setColour (juce::Colours::black.withAlpha (0.85f));
        g.setFont (juce::FontOptions (12.0f, juce::Font::bold));
        g.drawText (juce::String (i + 1), juce::Rectangle<float> (22.0f, 22.0f).withCentre (p), juce::Justification::centred);
    }

    if (dragging >= 0)
    {
        const float az = proc.apvts.getRawParameterValue (ParamID::az (dragging))->load();
        const float el = proc.apvts.getRawParameterValue (ParamID::el (dragging))->load();
        g.setColour (textCol);
        g.setFont (juce::FontOptions (12.0f));
        const float dist = proc.apvts.getRawParameterValue (ParamID::dist (dragging))->load();
        g.drawText ("Source " + juce::String (dragging + 1) + "   az " + juce::String (az, 1) + T ("\xc2\xb0   \xc3\xa9l ")
                      + juce::String (el, 1) + T ("\xc2\xb0   ") + juce::String (dist, 2) + " m",
                    getLocalBounds().removeFromBottom (16), juce::Justification::centredLeft);
    }
}

void SpaceView::mouseDown (const juce::MouseEvent& e)
{
    dragging = hitSource (e.position);
    if (dragging < 0)
        return;
    selected = dragging;
    if (onSelect) onSelect (selected);
    dragEl = proc.apvts.getRawParameterValue (ParamID::el (dragging))->load();
    for (auto id : { ParamID::az (dragging), ParamID::el (dragging) })
        if (auto* p = proc.apvts.getParameter (id)) p->beginChangeGesture();
    repaint();
}

void SpaceView::mouseDrag (const juce::MouseEvent& e)
{
    if (dragging < 0)
        return;
    float az, el;
    fromScreen (e.position, az, el);
    const float rot = proc.apvts.getRawParameterValue (ParamID::rotation)->load();
    // Glisser = azimut seul (l'élévation est conservée) ; Alt / Cmd = azimut + élévation
    const bool free = e.mods.isAltDown() || e.mods.isCommandDown();
    proc.setSourcePosition (dragging, wrap (az - rot), free ? el : dragEl);
    repaint();
}

void SpaceView::mouseUp (const juce::MouseEvent&)
{
    if (dragging < 0)
        return;
    for (auto id : { ParamID::az (dragging), ParamID::el (dragging) })
        if (auto* p = proc.apvts.getParameter (id)) p->endChangeGesture();
    dragging = -1;
    repaint();
}

void SpaceView::mouseDoubleClick (const juce::MouseEvent& e)
{
    // Double-clic sur une source : retour sur l'horizon
    const int i = hitSource (e.position);
    if (i < 0) return;
    if (auto* p = proc.apvts.getParameter (ParamID::el (i)))
    {
        p->beginChangeGesture();
        p->setValueNotifyingHost (p->convertTo0to1 (0.0f));
        p->endChangeGesture();
    }
    repaint();
}

void SpaceView::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w)
{
    // Molette sur une source : distance
    const int i = hitSource (e.position);
    if (i < 0) return;
    if (auto* p = proc.apvts.getParameter (ParamID::dist (i)))
    {
        const float d = proc.apvts.getRawParameterValue (ParamID::dist (i))->load();
        const float nd = juce::jlimit (0.5f, 30.0f, d * std::pow (2.0f, w.deltaY * (w.isReversed ? -1.0f : 1.0f)));
        p->beginChangeGesture();
        p->setValueNotifyingHost (p->convertTo0to1 (nd));
        p->endChangeGesture();
    }
    selected = i;
    if (onSelect) onSelect (i);
    repaint();
}

//==============================================================================
SourceRow::SourceRow (BinauraliserProcessor& p, int i) : proc (p), index (i)
{
    addAndMakeVisible (name);
    name.setFont (juce::FontOptions (13.0f, juce::Font::bold));
    name.setColour (juce::Label::textColourId, sourceColour (i));
    refreshName();

    for (auto* s : { &az, &el, &dist, &gain })
    {
        s->setSliderStyle (juce::Slider::LinearHorizontal);
        s->setTextBoxStyle (juce::Slider::TextBoxRight, false, 56, 20);
        s->setColour (juce::Slider::trackColourId, sourceColour (i).withAlpha (0.6f));
        addAndMakeVisible (*s);
    }
    azAtt   = std::make_unique<Att> (proc.apvts, ParamID::az (i), az);
    elAtt   = std::make_unique<Att> (proc.apvts, ParamID::el (i), el);
    distAtt = std::make_unique<Att> (proc.apvts, ParamID::dist (i), dist);
    gainAtt = std::make_unique<Att> (proc.apvts, ParamID::gain (i), gain);
    dist.setDoubleClickReturnValue (true, (double) referenceDistance);
    az.setDoubleClickReturnValue (true, 0.0);
    el.setDoubleClickReturnValue (true, 0.0);
    gain.setDoubleClickReturnValue (true, 0.0);
}

void SourceRow::refreshName()
{
    name.setText (proc.channelName (index), juce::dontSendNotification);
}

void SourceRow::paint (juce::Graphics& g)
{
    g.setColour (highlighted ? panel.brighter (0.12f) : panel);
    g.fillRoundedRectangle (getLocalBounds().toFloat().reduced (0.0f, 1.0f), 3.0f);
}

void SourceRow::resized()
{
    auto r = getLocalBounds().reduced (4, 2);
    name.setBounds (r.removeFromLeft (44));
    const int w = r.getWidth();
    az.setBounds (r.removeFromLeft (w * 32 / 100));
    el.setBounds (r.removeFromLeft (w * 24 / 100));
    dist.setBounds (r.removeFromLeft (w * 23 / 100));
    gain.setBounds (r);
}

//==============================================================================
BinauraliserEditor::BinauraliserEditor (BinauraliserProcessor& p)
    : AudioProcessorEditor (&p), proc (p), space (p)
{
    setLookAndFeel (&lnf);

    addAndMakeVisible (space);
    space.onSelect = [this] (int i)
    {
        for (int k = 0; k < rows.size(); ++k)
        {
            rows[k]->highlighted = (k == i);
            rows[k]->repaint();
        }
    };

    auto setupLabel = [this] (juce::Label& l, const juce::String& t)
    {
        l.setText (t, juce::dontSendNotification);
        l.setColour (juce::Label::textColourId, textCol.withAlpha (0.7f));
        l.setFont (juce::FontOptions (12.0f));
        addAndMakeVisible (l);
    };
    setupLabel (layoutLabel, T ("Disposition"));
    setupLabel (hrtfLabel, "HRTF");
    setupLabel (rotLabel, T ("Rotation sc\xc3\xa8ne"));
    setupLabel (masterLabel, "Master");
    setupLabel (headerAz, T ("Azimut (+ = gauche)"));
    setupLabel (headerEl, T ("\xc3\x89l\xc3\xa9vation"));
    setupLabel (headerDist, "Distance");
    setupLabel (headerGain, "Gain");
    setupLabel (floorLabel, T ("R\xc3\xa9" "flexion sol"));
    setupLabel (ceilLabel, T ("R\xc3\xa9" "flexion plafond"));
    tooltipWindow = std::make_unique<juce::TooltipWindow> (this);
    setupLabel (reflLevelHeader, "Niveau");
    setupLabel (reflHeightHeader, T ("Hauteur (oreilles \xe2\x86\x94 surface)"));
    setupLabel (reflDampHeader, T ("Absorption des aigus"));
    floorLabel.setTooltip (T ("Premi\xc3\xa8re r\xc3\xa9" "flexion sur le sol (source image sous le sol)"));
    ceilLabel.setTooltip (T ("Premi\xc3\xa8re r\xc3\xa9" "flexion sur le plafond (source image au-dessus du plafond)"));
    setupLabel (hrtfName, {});
    hrtfName.setColour (juce::Label::textColourId, accent);

    layoutBox.addItemList (layoutNames(), 1);
    layoutBox.setSelectedItemIndex ((int) proc.getLayout(), juce::dontSendNotification);
    addAndMakeVisible (layoutBox);

    applyLayoutBtn.setButtonText ("Appliquer");
    applyLayoutBtn.onClick = [this]
    {
        proc.applyLayout ((Layout) juce::jmax (0, layoutBox.getSelectedItemIndex()), proc.getNumSources());
    };
    addAndMakeVisible (applyLayoutBtn);

    loadSofaBtn.setButtonText (T ("Charger SOFA\xe2\x80\xa6"));
    loadSofaBtn.onClick = [this] { chooseSofa(); };
    addAndMakeVisible (loadSofaBtn);

    defaultHrtfBtn.setButtonText (T ("KU100 (d\xc3\xa9" "faut)"));
    defaultHrtfBtn.onClick = [this] { proc.useBuiltInHrtf(); status.setText (T ("HRTF par d\xc3\xa9" "faut"), juce::dontSendNotification); };
    addAndMakeVisible (defaultHrtfBtn);

    for (auto* s : { &floorGainSlider, &floorHeightSlider, &floorDampSlider, &ceilGainSlider, &ceilHeightSlider, &ceilDampSlider })
    {
        s->setSliderStyle (juce::Slider::LinearHorizontal);
        s->setTextBoxStyle (juce::Slider::TextBoxRight, false, s == &floorDampSlider || s == &ceilDampSlider ? 104 : 64, 20);
        addAndMakeVisible (*s);
    }
    using SA = juce::AudioProcessorValueTreeState::SliderAttachment;
    floorGainAtt   = std::make_unique<SA> (proc.apvts, ParamID::floorGain,   floorGainSlider);
    floorHeightAtt = std::make_unique<SA> (proc.apvts, ParamID::floorHeight, floorHeightSlider);
    ceilGainAtt    = std::make_unique<SA> (proc.apvts, ParamID::ceilGain,    ceilGainSlider);
    ceilHeightAtt  = std::make_unique<SA> (proc.apvts, ParamID::ceilHeight,  ceilHeightSlider);
    floorDampAtt   = std::make_unique<SA> (proc.apvts, ParamID::floorDamp,   floorDampSlider);
    ceilDampAtt    = std::make_unique<SA> (proc.apvts, ParamID::ceilDamp,    ceilDampSlider);
    floorDampSlider.setDoubleClickReturnValue (true, 30.0);
    ceilDampSlider.setDoubleClickReturnValue (true, 30.0);
    floorGainSlider.setDoubleClickReturnValue (true, -6.0);
    ceilGainSlider.setDoubleClickReturnValue (true, -60.0);
    floorHeightSlider.setDoubleClickReturnValue (true, 1.5);
    ceilHeightSlider.setDoubleClickReturnValue (true, 1.5);

    for (auto* s : { &rotSlider, &masterSlider })
    {
        s->setSliderStyle (juce::Slider::LinearHorizontal);
        s->setTextBoxStyle (juce::Slider::TextBoxRight, false, 64, 20);
        s->setDoubleClickReturnValue (true, 0.0);
        addAndMakeVisible (*s);
    }
    rotAtt    = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, ParamID::rotation, rotSlider);
    masterAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, ParamID::master, masterSlider);

    status.setColour (juce::Label::textColourId, textCol.withAlpha (0.6f));
    status.setFont (juce::FontOptions (12.0f));
    status.setText (T ("Glisser une source : azimut. Alt/Cmd + glisser : + \xc3\xa9l\xc3\xa9vation. Molette : distance. Double-clic : retour \xc3\xa0 l'horizon."),
                    juce::dontSendNotification);
    addAndMakeVisible (status);

    hrtfName.setText (proc.getHrtfName(), juce::dontSendNotification);
    rebuildRows();
    setResizable (true, true);
    setResizeLimits (940, 700, 1900, 1300);
    setSize (1060, 760);
    startTimerHz (30);
}

BinauraliserEditor::~BinauraliserEditor()
{
    setLookAndFeel (nullptr);
}

void BinauraliserEditor::rebuildRows()
{
    rows.clear();
    lastSources = proc.getNumSources();
    for (int i = 0; i < lastSources; ++i)
        addAndMakeVisible (rows.add (new SourceRow (proc, i)));
    resized();
}

void BinauraliserEditor::chooseSofa()
{
    chooser = std::make_unique<juce::FileChooser> ("Choisir un fichier SOFA (SimpleFreeFieldHRIR)",
                                                   proc.getSofaFile().existsAsFile() ? proc.getSofaFile()
                                                                                     : juce::File::getSpecialLocation (juce::File::userDocumentsDirectory),
                                                   "*.sofa");
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                          [this] (const juce::FileChooser& fc)
                          {
                              const auto f = fc.getResult();
                              if (f == juce::File()) return;
                              juce::String err;
                              if (proc.loadSofa (f, err))
                                  status.setText (T ("SOFA charg\xc3\xa9 : ") + f.getFileName(), juce::dontSendNotification);
                              else
                                  status.setText ("Impossible de lire " + f.getFileName() + " : " + err, juce::dontSendNotification);
                          });
}

void BinauraliserEditor::paint (juce::Graphics& g)
{
    g.fillAll (bg);
    g.setColour (textCol);
    g.setFont (juce::FontOptions (18.0f, juce::Font::bold));
    g.drawText ("Binauraliser", 14, 8, 200, 24, juce::Justification::centredLeft);

    // Vumètres de sortie L / R
    auto m = juce::Rectangle<int> (getWidth() - 34, 12, 20, 62);
    for (int c = 0; c < 2; ++c)
    {
        auto bar = m.removeFromLeft (9).toFloat();
        m.removeFromLeft (2);
        g.setColour (panel);
        g.fillRect (bar);
        const float v = meterValue (outLevels[(size_t) c]);
        g.setColour (outLevels[(size_t) c] > 1.0f ? juce::Colours::red : accent);
        g.fillRect (bar.withTop (bar.getBottom() - bar.getHeight() * v));
    }
}

void BinauraliserEditor::resized()
{
    auto r = getLocalBounds().reduced (12);
    r.removeFromRight (30);   // vumètres

    auto top = r.removeFromTop (70);
    top.removeFromLeft (150);
    auto line1 = top.removeFromTop (32).reduced (0, 3);
    layoutLabel.setBounds (line1.removeFromLeft (80));
    applyLayoutBtn.setBounds (line1.removeFromRight (100));
    line1.removeFromRight (6);
    layoutBox.setBounds (line1);

    auto line2 = top.removeFromTop (32).reduced (0, 3);
    hrtfLabel.setBounds (line2.removeFromLeft (80));
    defaultHrtfBtn.setBounds (line2.removeFromRight (120));
    line2.removeFromRight (6);
    loadSofaBtn.setBounds (line2.removeFromRight (130));
    line2.removeFromRight (6);
    hrtfName.setBounds (line2);

    status.setBounds (r.removeFromBottom (20));
    r.removeFromBottom (4);

    const int side = juce::jmin (r.getHeight(), r.getWidth() * 44 / 100);
    space.setBounds (r.removeFromLeft (side));
    r.removeFromLeft (12);

    // Réflexions, rotation de scène et master sous la liste des sources
    auto bottom = r.removeFromBottom (140);
    {
        auto head = bottom.removeFromTop (18);
        head.removeFromLeft (110);
        const int w = head.getWidth();
        reflLevelHeader.setBounds (head.removeFromLeft (w * 30 / 100));
        reflHeightHeader.setBounds (head.removeFromLeft (w * 30 / 100));
        reflDampHeader.setBounds (head);
    }
    auto reflLine = [&] (juce::Label& l, juce::Slider& level, juce::Slider& height, juce::Slider& damp)
    {
        auto line = bottom.removeFromTop (30).reduced (0, 3);
        l.setBounds (line.removeFromLeft (110));
        const int w = line.getWidth();
        level.setBounds (line.removeFromLeft (w * 30 / 100));
        height.setBounds (line.removeFromLeft (w * 30 / 100));
        damp.setBounds (line);
    };
    reflLine (floorLabel, floorGainSlider, floorHeightSlider, floorDampSlider);
    reflLine (ceilLabel, ceilGainSlider, ceilHeightSlider, ceilDampSlider);
    bottom.removeFromTop (4);
    auto rl = bottom.removeFromTop (30).reduced (0, 3);
    rotLabel.setBounds (rl.removeFromLeft (120));
    rotSlider.setBounds (rl);
    auto ml = bottom.removeFromTop (30).reduced (0, 3);
    masterLabel.setBounds (ml.removeFromLeft (120));
    masterSlider.setBounds (ml);
    r.removeFromBottom (8);

    auto header = r.removeFromTop (20);
    header.removeFromLeft (48);
    const int w = header.getWidth();
    headerAz.setBounds (header.removeFromLeft (w * 32 / 100));
    headerEl.setBounds (header.removeFromLeft (w * 24 / 100));
    headerDist.setBounds (header.removeFromLeft (w * 23 / 100));
    headerGain.setBounds (header);

    const int rowH = juce::jlimit (20, 34, rows.isEmpty() ? 30 : r.getHeight() / rows.size());
    for (auto* row : rows)
        row->setBounds (r.removeFromTop (rowH));
}

void BinauraliserEditor::timerCallback()
{
    if (proc.getNumSources() != lastSources)
        rebuildRows();

    if (const int stamp = proc.uiStamp.load(); stamp != lastStamp)
    {
        lastStamp = stamp;
        layoutBox.setSelectedItemIndex ((int) proc.getLayout(), juce::dontSendNotification);
        hrtfName.setText (proc.getHrtfName(), juce::dontSendNotification);
        for (auto* row : rows) row->refreshName();
    }

    for (int i = 0; i < maxSources; ++i)
    {
        const float pk = proc.popInputPeak (i);
        auto& l = space.levels[(size_t) i];
        l = juce::jmax (pk, l * 0.85f);
    }
    for (int c = 0; c < 2; ++c)
    {
        const float pk = proc.popOutputPeak (c);
        outLevels[(size_t) c] = juce::jmax (pk, outLevels[(size_t) c] * 0.85f);
    }
    space.repaint();
    repaint (getWidth() - 40, 0, 40, 80);
}
