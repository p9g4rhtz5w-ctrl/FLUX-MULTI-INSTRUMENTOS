#include "PianoRoll.h"

namespace flux
{
namespace
{
    bool isBlackKey (int n) { const int p = n % 12; return p == 1 || p == 3 || p == 6 || p == 8 || p == 10; }
}

Grid::Grid (FluxProcessor& p, RollState& s) : proc (p), st (s) { setWantsKeyboardFocus (true); }

int Grid::noteUnder (const Sequence& s, juce::Point<int> p) const
{
    for (int i = (int) s.notes.size(); --i >= 0;)
    {
        const auto& n = s.notes[(size_t) i];
        if (juce::Rectangle<float> (xFor (s, n.start), yFor (n.pitch), (float) n.length * beatW (s), st.rowH)
                .contains (p.toFloat()))
            return i;
    }
    return -1;
}

void Grid::paint (juce::Graphics& g)
{
    const auto s = proc.sequence();
    g.fillAll (col::bg.brighter (0.05f));
    g.saveState();
    g.reduceClipRegion (keyW, rulerH, getWidth() - keyW, getHeight() - rulerH);
    if (! automation)
        for (int p = topNote; yFor (p) < (float) getHeight() && p >= 0; --p)
        {
            g.setColour (isBlackKey (p) ? col::bg : col::panel);
            g.fillRect ((float) keyW, yFor (p), (float) getWidth(), st.rowH - 1.0f);
        }
    for (double b = 0; b <= s.beats(); b += juce::jmax (0.25, st.snap))
    {
        const bool bar = std::fmod (b, 4.0) < 1.0e-6, beat = std::fmod (b, 1.0) < 1.0e-6;
        g.setColour (col::edge.withAlpha (bar ? 1.0f : beat ? 0.6f : 0.25f));
        g.fillRect (xFor (s, b), (float) rulerH, bar ? 2.0f : 1.0f, (float) getHeight());
    }

    if (! automation)
    {
        for (int i = 0; i < (int) s.notes.size(); ++i)
        {
            const auto& n = s.notes[(size_t) i];
            const juce::Rectangle<float> r (xFor (s, n.start), yFor (n.pitch) + 1.0f,
                                            (float) n.length * beatW (s) - 1.0f, st.rowH - 2.0f);
            g.setColour (col::violet.withMultipliedBrightness (0.55f + 0.6f * n.velocity));
            g.fillRoundedRectangle (r, 3.0f);
            if (st.selected.count (i)) { g.setColour (juce::Colours::white); g.drawRoundedRectangle (r, 3.0f, 2.0f); }
            if (n.slide)
            {
                Slide sl;
                sl.to = n.target * n.amount;
                sl.curve = n.curve;
                sl.points = n.points;
                const double secondsPerBeat = 60.0 / proc.shownBpm.load();
                const float x0 = r.getX() + r.getWidth() * n.from;
                const float x1 = x0 + (float) (n.timeMs * 0.001 / secondsPerBeat) * beatW (s);
                juce::Path path;
                path.startNewSubPath (r.getX(), r.getCentreY());
                path.lineTo (x0, r.getCentreY());
                for (int k = 1; k <= 24; ++k)
                    path.lineTo (x0 + (x1 - x0) * (float) k / 24.0f, r.getCentreY() - sl.to * sl.shape ((float) k / 24.0f) * st.rowH);
                path.lineTo (juce::jmax (x1, r.getRight()), r.getCentreY() - sl.to * st.rowH);
                g.setColour (col::amber);
                g.strokePath (path, juce::PathStrokeType (2.2f));
                drawText (g, "Slide", { (int) r.getX() + 2, (int) r.getY() - 13, 50, 12 }, 11.0f, col::amber);
            }
        }
    }
    else
    {
        const auto& points = s.lanes[(size_t) st.lane];
        auto at = [&] (const Point& p) { return juce::Point<float> (xFor (s, p.beat),
                                  rulerH + 6.0f + (1.0f - p.value) * (float) (getHeight() - rulerH - 12)); };
        if (! points.empty())
        {
            juce::Path path;
            path.startNewSubPath ((float) keyW, at (points.front()).y);
            for (const auto& p : points) path.lineTo (at (p));
            path.lineTo ((float) getWidth(), at (points.back()).y);
            g.setColour (col::violet.brighter());
            g.strokePath (path, juce::PathStrokeType (2.0f));
            for (const auto& p : points) g.fillEllipse (juce::Rectangle<float> (10, 10).withCentre (at (p)));
        }
        else
            drawText (g, juce::String ("Clic para crear puntos de ") + laneNames[st.lane], getLocalBounds(), 15.0f,
                      col::dim, juce::Justification::centred);
    }
    if (! box.isEmpty()) { g.setColour (col::cyan); g.drawRect (box); }
    g.setColour (col::cyan);
    g.fillRect (xFor (s, proc.playBeat.load()), (float) rulerH, 1.5f, (float) getHeight());
    g.restoreState();

    for (int bar = 0; bar < s.bars; ++bar)
        if (xFor (s, bar * 4.0) >= keyW - 1)
            drawText (g, juce::String (bar + 1), { (int) xFor (s, bar * 4.0) + 3, 1, 30, rulerH - 2 }, 12.0f);
    if (automation)
        drawText (g, "100%\n\n0%", { 6, rulerH, keyW - 12, getHeight() - rulerH }, 12.0f, col::dim);
    else
        for (int p = topNote; yFor (p) < (float) getHeight() && p >= 0; --p)
        {
            g.setColour (isBlackKey (p) ? juce::Colour (0xff15172a) : juce::Colour (0xffd8dcf0));
            g.fillRect (0.0f, yFor (p), (float) keyW - 2.0f, st.rowH - 1.0f);
            if (p % 12 == 0)
                drawText (g, "C" + juce::String (p / 12 - 1), { 30, (int) yFor (p), 36, (int) st.rowH }, 11.0f,
                          col::bg, juce::Justification::centredRight);
        }
}

void Grid::mouseDown (const juce::MouseEvent& e)
{
    grabKeyboardFocus();
    auto s = proc.sequence();
    before = s;
    dragNote = dragPoint = -1;
    box = {};

    if (! automation && e.x < keyW)                       // teclado vertical: escuchar
    {
        const int p = pitchAt (e.y);
        proc.keyboardState.noteOn (1, juce::jlimit (0, 127, p), 0.8f);
        dragNote = -2 - p;
        return;
    }
    if (automation)
    {
        auto& points = s.lanes[(size_t) st.lane];
        const auto value = juce::jlimit (0.0f, 1.0f, 1.0f - (float) (e.y - rulerH - 6) / (float) (getHeight() - rulerH - 12));
        for (int i = 0; i < (int) points.size(); ++i)
            if (std::abs (xFor (s, points[(size_t) i].beat) - (float) e.x) < 8.0f) dragPoint = i;
        if (e.mods.isPopupMenu())
        {
            if (dragPoint >= 0) points.erase (points.begin() + dragPoint);
            dragPoint = -1;
        }
        else if (dragPoint < 0 && (int) points.size() < maxPoints)
        {
            const Point added { juce::jlimit (0.0, s.beats(), snapped (beatAt (s, e.x))), value };
            auto it = std::lower_bound (points.begin(), points.end(), added,
                                        [] (const Point& a, const Point& b) { return a.beat < b.beat; });
            dragPoint = (int) (points.insert (it, added) - points.begin());
        }
        proc.setSequence (s);
        before = s;
        repaint();
        return;
    }

    const int i = noteUnder (s, e.getPosition());
    if (e.mods.isPopupMenu())
    {
        if (i >= 0) { s.notes.erase (s.notes.begin() + i); st.selected.clear(); proc.setSequence (s); }
    }
    else if (i >= 0)
    {
        if (e.mods.isShiftDown()) { if (st.selected.erase (i) == 0) st.selected.insert (i); }
        else if (st.selected.count (i) == 0) st.selected = { i };
        dragNote = i;
        const auto& n = s.notes[(size_t) i];
        resizing = (float) e.x > xFor (s, n.start + n.length) - 7.0f;
        proc.keyboardState.noteOn (1, n.pitch, n.velocity);
        proc.keyboardState.noteOff (1, n.pitch, 0.0f);
    }
    else if (e.mods.isCommandDown())
        box = { e.x, e.y, 0, 0 };
    else if ((int) s.notes.size() < maxNotes)
    {
        Note n;
        const double step = st.snap > 0 ? st.snap : 0.25;
        n.start = juce::jlimit (0.0, s.beats() - step, std::floor (beatAt (s, e.x) / step) * step);
        n.length = juce::jmax (step, 1.0);
        n.pitch = juce::jlimit (0, 127, pitchAt (e.y));
        n.curve = (int) proc.value ("slidecurve");
        n.timeMs = proc.value ("slidetime");
        n.amount = proc.value ("slideamount");
        s.notes.push_back (n);
        dragNote = (int) s.notes.size() - 1;
        st.selected = { dragNote };
        resizing = true;
        proc.setSequence (s);
        before = s;
        proc.keyboardState.noteOn (1, n.pitch, n.velocity);
        proc.keyboardState.noteOff (1, n.pitch, 0.0f);
    }
    repaint();
}

void Grid::mouseDrag (const juce::MouseEvent& e)
{
    auto s = before;
    if (automation)
    {
        auto& points = s.lanes[(size_t) st.lane];
        if (dragPoint < 0 || dragPoint >= (int) points.size()) return;
        const double low = dragPoint > 0 ? points[(size_t) dragPoint - 1].beat : 0.0;
        const double high = dragPoint + 1 < (int) points.size() ? points[(size_t) dragPoint + 1].beat : s.beats();
        points[(size_t) dragPoint] = { juce::jlimit (low, high, snapped (beatAt (s, e.x))),
            juce::jlimit (0.0f, 1.0f, 1.0f - (float) (e.y - rulerH - 6) / (float) (getHeight() - rulerH - 12)) };
        proc.setSequence (s);
    }
    else if (! box.isEmpty() || (e.mods.isCommandDown() && dragNote == -1))
    {
        box = juce::Rectangle<int> (e.getMouseDownPosition(), e.getPosition());
        st.selected.clear();
        for (int i = 0; i < (int) s.notes.size(); ++i)
        {
            const auto& n = s.notes[(size_t) i];
            if (box.toFloat().intersects (juce::Rectangle<float> (xFor (s, n.start), yFor (n.pitch), (float) n.length * beatW (s), st.rowH)))
                st.selected.insert (i);
        }
    }
    else if (dragNote >= 0 && dragNote < (int) s.notes.size())
    {
        const double delta = (double) e.getDistanceFromDragStartX() / beatW (s);
        const int semis = -(int) std::round ((float) e.getDistanceFromDragStartY() / st.rowH);
        for (int i : st.selected)
        {
            if (i >= (int) s.notes.size()) continue;
            auto& n = s.notes[(size_t) i];
            if (resizing) n.length = juce::jlimit (0.0625, s.beats() - n.start, snapped (n.length + delta) > 0 ? snapped (n.length + delta) : st.snap);
            else if (e.getDistanceFromDragStart() > 3)
            {
                n.start = juce::jlimit (0.0, juce::jmax (0.0, s.beats() - n.length), snapped (n.start + delta));
                n.pitch = juce::jlimit (0, 127, n.pitch + semis);
            }
        }
        proc.setSequence (s);
    }
    repaint();
}

void Grid::mouseUp (const juce::MouseEvent&)
{
    if (dragNote <= -2) proc.keyboardState.noteOff (1, juce::jlimit (0, 127, -2 - dragNote), 0.0f);
    dragNote = -1;
    box = {};
    repaint();
}

void Grid::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w)
{
    if (e.mods.isCommandDown())    st.zoomX = juce::jlimit (1.0f, 8.0f, st.zoomX * (w.deltaY > 0 ? 1.2f : 1.0f / 1.2f));
    else if (e.mods.isAltDown())   st.rowH = juce::jlimit (9.0f, 34.0f, st.rowH + (w.deltaY > 0 ? 2.0f : -2.0f));
    else if (e.mods.isShiftDown()) scrollX -= w.deltaY * 300.0f;
    else                           topNote = juce::jlimit (24, 127, topNote + (w.deltaY > 0 ? 2 : -2));
    scrollX = juce::jlimit (0.0f, (float) (getWidth() - keyW) * (st.zoomX - 1.0f), scrollX);
    repaint();
}

void Grid::copy()
{
    const auto s = proc.sequence();
    st.clipboard.clear();
    for (int i : st.selected) if (i < (int) s.notes.size()) st.clipboard.push_back (s.notes[(size_t) i]);
}

void Grid::paste()
{
    if (st.clipboard.empty()) return;
    auto s = proc.sequence();
    double first = 1.0e9, end = 0.0;
    for (const auto& n : st.clipboard) { first = juce::jmin (first, n.start); end = juce::jmax (end, n.start + n.length); }
    double at = snapped (proc.playBeat.load());
    if (at <= 0.0) at = end;                                 // detenido: justo despues
    st.selected.clear();
    for (auto n : st.clipboard)
    {
        n.start += at - first;
        if (n.start + n.length <= s.beats() + 1.0e-6 && (int) s.notes.size() < maxNotes)
        {
            st.selected.insert ((int) s.notes.size());
            s.notes.push_back (n);
        }
    }
    proc.setSequence (s);
    repaint();
}

void Grid::duplicate() { copy(); paste(); }

void Grid::erase()
{
    auto s = proc.sequence();
    if (automation) s.lanes[(size_t) st.lane].clear();
    else
    {
        for (auto it = st.selected.rbegin(); it != st.selected.rend(); ++it)
            if (*it < (int) s.notes.size()) s.notes.erase (s.notes.begin() + *it);
        st.selected.clear();
    }
    proc.setSequence (s);
    repaint();
}

void Grid::quantise()
{
    auto s = proc.sequence();
    for (int i = 0; i < (int) s.notes.size(); ++i)
        if (st.selected.empty() || st.selected.count (i))
        {
            auto& n = s.notes[(size_t) i];
            n.start = juce::jmin (snapped (n.start), s.beats() - n.length);
            n.length = juce::jmax (st.snap > 0 ? st.snap : 0.25, snapped (n.length));
        }
    proc.setSequence (s);
    repaint();
}

void Grid::transpose (int semis)
{
    auto s = proc.sequence();
    for (int i = 0; i < (int) s.notes.size(); ++i)
        if (st.selected.empty() || st.selected.count (i))
            s.notes[(size_t) i].pitch = juce::jlimit (0, 127, s.notes[(size_t) i].pitch + semis);
    proc.setSequence (s);
    repaint();
}

void Grid::toggleSlide()
{
    auto s = proc.sequence();
    for (int i : st.selected)
    {
        if (i >= (int) s.notes.size()) continue;
        auto& n = s.notes[(size_t) i];
        n.slide = ! n.slide;
        if (n.slide)                               // destino: la nota siguiente
        {
            double best = 1.0e9;
            for (const auto& other : s.notes)
                if (other.start > n.start && other.start < best) { best = other.start; n.target = (float) (other.pitch - n.pitch); }
        }
    }
    proc.setSequence (s);
    repaint();
}

bool Grid::keyPressed (const juce::KeyPress& k)
{
    const bool cmd = k.getModifiers().isCommandDown();
    if (cmd && k.getKeyCode() == 'C') copy();
    else if (cmd && k.getKeyCode() == 'V') paste();
    else if (cmd && k.getKeyCode() == 'D') duplicate();
    else if (k == juce::KeyPress::deleteKey || k == juce::KeyPress::backspaceKey) erase();
    else if (k.getKeyCode() == juce::KeyPress::upKey)   transpose (cmd ? 12 : 1);
    else if (k.getKeyCode() == juce::KeyPress::downKey) transpose (cmd ? -12 : -1);
    else return false;
    return true;
}

// ---------------------------------------------------------------- Editor de Slide
SlideEditor::SlideEditor (FluxProcessor& p, RollState& s) : proc (p), st (s)
{
    addAndMakeVisible (on);
    on.onClick = [this] { apply ([this] (Note& n) { n.slide = on.getToggleState(); }); };
    const double ranges[][3] = { { 0, 100, 1 }, { 10, 2000, 1 }, { 0, 95, 1 }, { -24, 24, 1 }, { 1, 100, 1 } };
    for (size_t i = 0; i < sliders.size(); ++i)
    {
        auto& sl = sliders[i];
        sl.setSliderStyle (juce::Slider::LinearHorizontal);
        sl.setTextBoxStyle (juce::Slider::TextBoxRight, false, 52, 20);
        sl.setRange (ranges[i][0], ranges[i][1], ranges[i][2]);
        sl.onValueChange = [this, i]
        {
            const float v = (float) sliders[i].getValue();
            apply ([i, v] (Note& n)
            {
                if (i == 0) n.amount = v / 100.0f;
                if (i == 1) n.timeMs = v;
                if (i == 2) n.from = v / 100.0f;
                if (i == 3) n.target = v;
                if (i == 4) n.velocity = v / 100.0f;
            });
        };
        addAndMakeVisible (sl);
    }
    curve.addItemList ({ "Linear", "Smooth", "Fast", "Exponential", "Custom" }, 1);
    curve.onChange = [this] { const int c = curve.getSelectedId() - 1; apply ([c] (Note& n) { n.curve = c; }); };
    addAndMakeVisible (curve);
}

void SlideEditor::resized()
{
    on.setBounds (10, 30, getWidth() - 20, 24);
    for (int i = 0; i < 5; ++i) sliders[(size_t) i].setBounds (84, 62 + i * 30, getWidth() - 94, 24);
    curve.setBounds (84, 214, getWidth() - 94, 26);
}

void SlideEditor::apply (std::function<void (Note&)> change)
{
    auto s = proc.sequence();
    for (int i : st.selected) if (i < (int) s.notes.size()) change (s.notes[(size_t) i]);
    proc.setSequence (s);
    repaint();
}

void SlideEditor::refresh()
{
    const auto s = proc.sequence();
    const bool has = ! st.selected.empty() && *st.selected.begin() < (int) s.notes.size();
    setEnabled (has);
    if (! has || juce::Component::isMouseButtonDownAnywhere()) { repaint(); return; }
    const auto& n = s.notes[(size_t) *st.selected.begin()];
    on.setToggleState (n.slide, juce::dontSendNotification);
    const double values[] = { n.amount * 100.0, n.timeMs, n.from * 100.0, n.target, n.velocity * 100.0 };
    for (size_t i = 0; i < sliders.size(); ++i) sliders[i].setValue (values[i], juce::dontSendNotification);
    curve.setSelectedId (n.curve + 1, juce::dontSendNotification);
    repaint();
}

void SlideEditor::paint (juce::Graphics& g)
{
    drawPanel (g, getLocalBounds());
    drawText (g, "SLIDE DE LA NOTA", { 12, 6, 250, 20 }, 14.0f, col::text, juce::Justification::centredLeft, true);
    const char* labels[] = { "Amount %", "Time ms", "Inicio %", "Destino st", "Velocity", "Curva" };
    for (int i = 0; i < 6; ++i)
        drawText (g, labels[i], { 10, i < 5 ? 62 + i * 30 : 215, 74, 24 }, 13.0f, col::dim.brighter());
    const auto p = plot();
    g.setColour (col::bg);
    g.fillRect (p);
    g.setColour (col::edge);
    g.drawRect (p);
    const auto s = proc.sequence();
    if (st.selected.empty() || *st.selected.begin() >= (int) s.notes.size())
    {
        drawText (g, "Selecciona una nota", p, 14.0f, col::dim, juce::Justification::centred);
        return;
    }
    const auto& n = s.notes[(size_t) *st.selected.begin()];
    Slide sl;
    sl.curve = n.curve;
    sl.points = n.points;
    juce::Path path;
    for (int k = 0; k <= 40; ++k)
    {
        const float t = (float) k / 40.0f;
        const juce::Point<float> pt ((float) p.getX() + t * (float) p.getWidth(), (float) p.getBottom() - sl.shape (t) * (float) p.getHeight());
        if (k == 0) path.startNewSubPath (pt); else path.lineTo (pt);
    }
    g.setColour (col::amber);
    g.strokePath (path, juce::PathStrokeType (2.0f));
    drawText (g, "Arrastra aqui para dibujar", p.reduced (4).removeFromTop (16), 11.0f, col::dim);
}

void SlideEditor::draw (const juce::MouseEvent& e)
{
    const auto p = plot();
    if (! isEnabled() || ! p.contains (e.getMouseDownPosition())) return;
    const int k = juce::jlimit (0, 2, (int) ((float) (e.x - p.getX()) / (float) p.getWidth() * 4.0f - 0.5f));
    const float v = juce::jlimit (0.0f, 1.0f, (float) (p.getBottom() - e.y) / (float) p.getHeight());
    apply ([k, v] (Note& n)
    {
        if (n.curve != custom) { Slide s; s.curve = n.curve; n.points = { s.shape (.25f), s.shape (.5f), s.shape (.75f) }; n.curve = custom; }
        n.points[(size_t) k] = v;
    });
    curve.setSelectedId (custom + 1, juce::dontSendNotification);
}

// ---------------------------------------------------------------- Piano Roll
juce::TextButton* PianoRoll::add (const juce::String& text, int width, std::function<void()> action)
{
    buttons.push_back (std::make_unique<juce::TextButton> (text));
    widths.push_back (width);
    auto* b = buttons.back().get();
    b->onClick = std::move (action);
    addAndMakeVisible (b);
    return b;
}

PianoRoll::PianoRoll (FluxProcessor& p, RollState& s, bool isCompact)
    : proc (p), st (s), compact (isCompact), grid (p, s), slideEditor (p, s)
{
    addAndMakeVisible (grid);
    addChildComponent (slideEditor);
    slideEditor.setVisible (! compact);
    add ("Play", 56, [this] { proc.play(); });
    add ("Stop", 56, [this] { proc.stop(); });
    automationButton = add ("Automation", 96, [this] { grid.automation = ! grid.automation; refresh(); });
    add ("Slide", 56, [this] { grid.toggleSlide(); });
    add ("Borrar", 62, [this] { grid.erase(); });
    add ("Duplicar", 72, [this] { grid.duplicate(); });
    add ("Cuantizar", 80, [this] { grid.quantise(); });
    if (! compact)
    {
        add ("Copiar", 62, [this] { grid.copy(); });
        add ("Pegar", 58, [this] { grid.paste(); });
        add ("-1", 34, [this] { grid.transpose (-1); });
        add ("+1", 34, [this] { grid.transpose (1); });
        add ("Zoom H-", 70, [this] { st.zoomX = juce::jmax (1.0f, st.zoomX / 1.5f); });
        add ("Zoom H+", 70, [this] { st.zoomX = juce::jmin (8.0f, st.zoomX * 1.5f); });
        add ("Zoom V-", 70, [this] { st.rowH = juce::jmax (9.0f, st.rowH - 3.0f); });
        add ("Zoom V+", 70, [this] { st.rowH = juce::jmin (34.0f, st.rowH + 3.0f); });
    }
    snap.addItemList ({ "Libre", "1/1", "1/2", "1/4", "1/8", "1/16" }, 1);
    snap.onChange = [this] { const double v[] = { 0, 4, 2, 1, 0.5, 0.25 }; st.snap = v[snap.getSelectedItemIndex()]; };
    snap.setSelectedItemIndex (5, juce::dontSendNotification);
    for (int i = 0; i < numLanes; ++i) lane.addItem (laneNames[i], i + 1);
    lane.onChange = [this] { st.lane = lane.getSelectedItemIndex(); repaint(); };
    for (int b : { 1, 2, 4, 8, 16 }) bars.addItem (juce::String (b) + " compases", b);
    bars.onChange = [this] { auto seq = proc.sequence(); seq.bars = bars.getSelectedId(); proc.setSequence (seq); };
    bpm.setSliderStyle (juce::Slider::IncDecButtons);
    bpm.setRange (30, 300, 1);
    bpm.setTextBoxStyle (juce::Slider::TextBoxLeft, false, 44, 24);
    bpm.setTextValueSuffix ("");
    bpm.onValueChange = [this] { proc.internalBpm = (float) bpm.getValue(); };
    follow.onClick = [this] { proc.followHost = follow.getToggleState(); };
    for (auto* c : std::initializer_list<juce::Component*> { &snap, &lane, &bars, &bpm, &follow }) addAndMakeVisible (c);
}

void PianoRoll::resized()
{
    int x = 0;
    for (size_t i = 0; i < buttons.size(); ++i)
    {
        buttons[i]->setBounds (x, 0, widths[i], 28);
        x += widths[i] + 4;
    }
    if (compact)
    {
        snap.setBounds (x, 0, 70, 28);
        lane.setBounds (x + 74, 0, 100, 28);
        bars.setBounds (x + 178, 0, 110, 28);
        bpm.setVisible (false);
        follow.setVisible (false);
        grid.setBounds (0, 32, getWidth(), getHeight() - 32);
    }
    else
    {
        snap.setBounds (0, 34, 90, 28);
        lane.setBounds (96, 34, 120, 28);
        bars.setBounds (222, 34, 130, 28);
        bpm.setBounds (400, 34, 130, 28);
        follow.setBounds (545, 34, 110, 28);
        grid.setBounds (0, 68, getWidth() - 292, getHeight() - 68);
        slideEditor.setBounds (getWidth() - 282, 68, 282, getHeight() - 68);
    }
}

void PianoRoll::paint (juce::Graphics& g)
{
    if (! compact)
        drawText (g, "BPM", { 362, 34, 36, 28 }, 13.0f, col::dim.brighter());
}

void PianoRoll::refresh()
{
    const auto s = proc.sequence();
    bars.setSelectedId (s.bars, juce::dontSendNotification);
    lane.setSelectedItemIndex (st.lane, juce::dontSendNotification);
    lane.setEnabled (grid.automation);
    automationButton->setToggleState (grid.automation, juce::dontSendNotification);
    automationButton->setButtonText (grid.automation ? "Ver notas" : "Automation");
    if (! juce::Component::isMouseButtonDownAnywhere())
        bpm.setValue (proc.shownBpm.load(), juce::dontSendNotification);
    follow.setToggleState (proc.followHost.load(), juce::dontSendNotification);
    if (! compact) slideEditor.refresh();
    grid.repaint();
}

// ---------------------------------------------------------------- Exportacion
ExportPanel::ExportPanel (FluxProcessor& p, bool isCompact) : proc (p), compact (isCompact)
{
    renderButton.onClick = [this] { render(); };
    folder.onClick = [this]
    {
        const auto f = proc.dataFolder.getChildFile ("Exports");
        f.createDirectory();
        f.revealToUser();
    };
    bits.addItem ("16 bit", 16); bits.addItem ("24 bit", 24); bits.addItem ("32 float", 32);
    bits.setSelectedId (24);
    rate.addItem ("44100 Hz", 44100); rate.addItem ("48000 Hz", 48000); rate.addItem ("96000 Hz", 96000);
    rate.setSelectedId (44100);
    tail.setToggleState (true, juce::dontSendNotification);
    name.setText ("FLUX melodia", false);
    name.setColour (juce::TextEditor::backgroundColourId, col::panel);
    addAndMakeVisible (renderButton);
    if (! compact)
        for (auto* c : std::initializer_list<juce::Component*> { &folder, &bits, &rate, &tail, &name })
            addAndMakeVisible (c);
}

juce::Rectangle<int> ExportPanel::dragZone() const
{
    return compact ? juce::Rectangle<int> (0, getHeight() - 95, getWidth(), 95)
                   : juce::Rectangle<int> (getWidth() - 430, 0, 430, getHeight());
}

void ExportPanel::resized()
{
    if (compact) { renderButton.setBounds (0, 0, getWidth(), getHeight() - 108); return; }
    renderButton.setBounds (0, 0, 280, getHeight());
    name.setBounds (296, 4, 300, 30);
    bits.setBounds (296, 40, 140, 28);
    rate.setBounds (442, 40, 154, 28);
    tail.setBounds (610, 4, 160, 30);
    folder.setBounds (610, 40, 160, 28);
}

ExportOptions ExportPanel::options() const
{
    ExportOptions o;
    o.bits = bits.getSelectedId();
    o.sampleRate = rate.getSelectedId();
    o.tail = tail.getToggleState();
    o.name = name.getText();
    return o;
}

void ExportPanel::render()
{
    juce::String error;
    const auto file = proc.exportWav (options(), error);
    message = error.isNotEmpty() ? error : "Guardado: " + file.getFileName();
    if (error.isEmpty() && compact) file.revealToUser();
    repaint();
}

void ExportPanel::paint (juce::Graphics& g)
{
    const auto z = dragZone();
    drawPanel (g, z);
    g.setColour (col::blue);
    const float dashes[] = { 6.0f, 4.0f };
    juce::Path outline, dashed;
    outline.addRoundedRectangle (z.toFloat().reduced (3.0f), 6.0f);
    juce::PathStrokeType (1.2f).createDashedStroke (dashed, outline, dashes, 2);
    g.fillPath (dashed);
    drawText (g, "Arrastra desde aqui a la Playlist\nde FL Studio o Ableton", z.withTrimmedBottom (20), 14.0f,
              col::text, juce::Justification::centred);
    drawText (g, message, z.withTrimmedTop (z.getHeight() - 26).reduced (6, 2), 12.0f, col::amber,
              juce::Justification::centred);
}

void ExportPanel::mouseDrag (const juce::MouseEvent& e)
{
    if (dragging || ! dragZone().contains (e.getMouseDownPosition()) || e.getDistanceFromDragStart() < 6) return;
    dragging = true;
    juce::String error;
    const auto file = proc.exportWav (options(), error);       // WAV real en disco
    message = error.isNotEmpty() ? error : "Arrastrando " + file.getFileName();
    repaint();
    if (error.isEmpty())
        juce::DragAndDropContainer::performExternalDragDropOfFiles ({ file.getFullPathName() }, false, this);
}
}
