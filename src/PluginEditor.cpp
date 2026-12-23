/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz (HEILANDZACK) */
#include "PluginEditor.h"
#include "SwtdGesture.h"
#include "WindowSize.h"
#include "UserPresets.h"
#include "TipsText.h"
#include "ManualText.h"
#include "Prospect.h"
using namespace hz_ui; using namespace hzp; using juce::Colour;

/* the layout is that of tools/design/front.py */
namespace {
const Colour AMBER(0xffffbe5c), INK(0xffffd68c);      /* one light for everything that shines: a candle's */
constexpr int YK = 818, FRAMES = 96, KNOB = 140, STOP = 150;
constexpr int rowK[8] = { BASS, SHINE, WIND, TREM, MIX, SIZE, SWELL, VOL };
int col(int i) { return juce::roundToInt(50 + 1400.0 / 13 * (i + 0.5)); }
const juce::Rectangle<int> WINDOW(50, 44, 1400, 576), DISPLAY(1139, 645, 302, 32), PREV(1139, 645, 34, 32), NEXT(1407, 645, 34, 32), SAVE(1357, 645, 50, 32), NAME(1173, 645, 184, 32);
/* a square picture made for the screen's pixels, put exactly on them (while the window is being resized it only stretches) */
void exact(juce::Graphics &g, const juce::Image &im, const juce::Component &c)
{
    const float s = g.getInternalContext().getPhysicalPixelScaleFactor(), unit = (float)c.getWidth(); g.setOpacity(1.0f);
    auto snap = [s](int v) { const float at = (float)v * s; return (std::round(at) - at) / s; };
    if (std::abs((float)im.getWidth() - unit * s) < 1.0f) g.drawImageTransformed(im, juce::AffineTransform::scale(1.0f / s).translated(snap(c.getX()), snap(c.getY())));
    else g.drawImageTransformed(im, juce::AffineTransform::scale(unit / (float)im.getWidth()));
}
}

Control::Control(Panel &p, int pr) : param(pr), panel(p), shade(0.95f + 0.10f * (float)((pr * 37 + 11) % 26) / 25.0f) { setMouseCursor(juce::MouseCursor::UpDownResizeCursor); setTitle(DEF[pr].name); }
bool Control::hitTest(int x, int y) { const float c = (float)getWidth() * 0.5f - 7.0f; return juce::Point<float>((float)x, (float)y).getDistanceFrom({ c, c }) < 45.0f; }
/* traces of use, each knob its own: hair-thin scratches and a dull thumb mark on the cap, turning with it; dust in the grip */
void Control::wear(int size)
{
    juce::Graphics g(made); const float s = (float)size / KNOB, c = (float)size * 0.5f - 7 * s, cap = 34.0f * s; juce::Random r(param * 7919 + 13); const float turn = juce::degreesToRadians(drawn * 270.0f - 135.0f);
    { juce::Graphics::ScopedSaveState keep(g); juce::Path round; round.addEllipse(c - cap, c - cap, 2 * cap, 2 * cap); g.reduceClipRegion(round); g.addTransform(juce::AffineTransform::rotation(turn, c, c));
      const float a = r.nextFloat() * 6.28f, d = cap * (0.25f + 0.4f * r.nextFloat()), mx = c + d * std::cos(a), my = c + d * std::sin(a), m = cap * (0.45f + 0.35f * r.nextFloat());
      g.setGradientFill(juce::ColourGradient(Colour(0xff8a7a66).withAlpha(0.05f + 0.07f * r.nextFloat()), mx, my, Colour(0x008a7a66), mx + m, my, true)); g.fillEllipse(mx - m, my - m, 2 * m, 2 * m);
      for (int i = 3 + r.nextInt(5); i > 0; i--) { const float b = r.nextFloat() * 6.28f, e = cap * 0.9f * r.nextFloat(), x = c + e * std::cos(b), y = c + e * std::sin(b), w = r.nextFloat() * 6.28f, l = cap * (0.15f + 0.5f * r.nextFloat()); g.setColour((r.nextInt(3) ? juce::Colours::white : juce::Colours::black).withAlpha(0.05f + 0.10f * r.nextFloat())); g.drawLine(x, y, x + l * std::cos(w), y + l * std::sin(w), 0.55f * s); } }
    for (int i = 4 + r.nextInt(7); i > 0; i--) { const float b = r.nextFloat() * 6.28f + turn, e = (37.0f + 5 * r.nextFloat()) * s, q = (0.35f + 0.4f * r.nextFloat()) * s; g.setColour(Colour(0xffb8ab98).withAlpha(0.16f + 0.2f * r.nextFloat())); g.fillEllipse(c + e * std::cos(b) - q, c + e * std::sin(b) - q, 2 * q, 2 * q); }
}
void Control::paint(juce::Graphics &g)
{
    auto *pr = panel.proc.param(param); const float n = pr->getValue();
    if (!panel.look().knob.empty()) {
        if (!made.isValid() || std::abs(n - drawn) > 1e-5f || madeFor != panel.look().knobSize) {      /* between two pictures of the turn: both, by their share */
            drawn = n; madeFor = panel.look().knobSize; const float p = n * (FRAMES - 1); const int a = juce::jlimit(0, FRAMES - 2, (int)p); const int m = juce::roundToInt((p - (float)a) * 256), u = juce::roundToInt(shade * 256);
            const auto &A = panel.look().knob[(size_t)a], &B = panel.look().knob[(size_t)a + 1];
            made = juce::Image(juce::Image::ARGB, madeFor, madeFor, false, juce::SoftwareImageType());
            { juce::Image::BitmapData o(made, juce::Image::BitmapData::writeOnly), x(A, juce::Image::BitmapData::readOnly), y(B, juce::Image::BitmapData::readOnly);
            for (int r = 0; r < madeFor; r++) { auto *d = o.getLinePointer(r); auto *s = x.getLinePointer(r); auto *t = y.getLinePointer(r);
                for (int c = 0; c < madeFor * 4; c += 4) { const int al = t[c + juce::PixelARGB::indexA]; for (int k = 0; k < 4; k++) { const int v = (s[c + k] * (256 - m) + t[c + k] * m) >> 8; d[c + k] = (uint8_t)(k == juce::PixelARGB::indexA ? v : juce::jmin(al, v * u >> 8)); } } } }
            wear(madeFor);
        }
        exact(g, made, *this);
    }
    if (panel.proc.midiLearn.isLearning(pr->getParameterIndex())) { const float c = (float)getWidth() * 0.5f - 7; g.setColour(AMBER); g.drawEllipse(c - 49, c - 49, 98, 98, 2.5f); }
}
void Control::mouseEnter(const juce::MouseEvent &) { panel.show(param); }
void Control::mouseExit(const juce::MouseEvent &) { if (!open) panel.show(-1); }
void Control::mouseDown(const juce::MouseEvent &e)
{
    auto *p = panel.proc.param(param);
    if (e.mods.isPopupMenu()) { swtd::MidiLearn::showMenuFor(*this, p); return; }
    if (e.mods.isCommandDown()) return;      /* (typing a value: swtd::ValueEntry) */
    start = p->getValue(); open = true; swtd::gestureBegin(p); panel.show(param);
}
void Control::mouseDrag(const juce::MouseEvent &e)
{
    if (!open) return;
    auto *p = panel.proc.param(param); const float v = juce::jlimit(0.0f, 1.0f, start - (float)e.getDistanceFromDragStartY() / (e.mods.isShiftDown() ? 1100.0f : 240.0f));
    if (std::abs(v - p->getValue()) > 1e-6f) p->setValueNotifyingHost(v);
}
void Control::mouseUp(const juce::MouseEvent &) { if (!open) return; open = false; swtd::gestureEnd(panel.proc.param(param)); if (!isMouseOver()) panel.show(-1); }
void Control::mouseDoubleClick(const juce::MouseEvent &e)
{
    if (e.mods.isPopupMenu()) return;
    auto *p = panel.proc.param(param); swtd::gestureTouch(this, p); p->setValueNotifyingHost(p->getDefaultValue()); start = p->getValue();
}
void Control::mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &w)
{
    const int s = swtd::wheelSteps(this, w); if (s == 0) return;
    auto *p = panel.proc.param(param); const float v = juce::jlimit(0.0f, 1.0f, p->getValue() + (float)s * 0.02f); if (std::abs(v - p->getValue()) < 1e-6f) return;
    swtd::gestureTouch(this, p); p->setValueNotifyingHost(v);
}


Stop::Stop(Panel &p, int s) : sound(s), panel(p) { setMouseCursor(juce::MouseCursor::PointingHandCursor); setTitle(SOUNDNAME[s]); }
bool Stop::hitTest(int x, int y) { const float c = (float)getWidth() * 0.5f - 7.0f; return juce::Point<float>((float)x, (float)y).getDistanceFrom({ c, c }) < 48.0f; }
void Stop::tick(float dt)
{
    const float to = juce::roundToInt(panel.proc.value(SOUND)) == sound ? 1.0f : 0.0f; glow = glow < 0 ? to : glow + (to - glow) * juce::jmin(1.0f, dt * 15); if (std::abs(glow - to) < 0.01f) glow = to;
    if (std::abs(glow - shown) > 0.004f || panel.proc.midiLearn.isLearning(panel.proc.param(SOUND)->getParameterIndex())) repaint();
}
void Stop::paint(juce::Graphics &g)
{
    shown = glow; const auto &l = panel.look(); if (!l.stop[sound][0].isValid()) return; const float k = juce::jmax(0.0f, glow);
    if (k < 1) exact(g, l.stop[sound][0], *this);
    if (k > 0) { g.beginTransparencyLayer(k); exact(g, l.stop[sound][1], *this); g.endTransparencyLayer(); }
    if (k > 0) { const float c = (float)getWidth() * 0.5f - 7, r = 66; juce::ColourGradient q(AMBER.withAlpha(0.10f * k), c, c, AMBER.withAlpha(0.0f), c + r, c, true); q.addColour(0.6, AMBER.withAlpha(0.055f * k)); g.setGradientFill(q); g.fillEllipse(c - r, c - r, 2 * r, 2 * r); }
    if (panel.proc.midiLearn.isLearning(panel.proc.param(SOUND)->getParameterIndex())) { const float c = (float)getWidth() * 0.5f - 7; g.setColour(AMBER); g.drawEllipse(c - 52, c - 52, 104, 104, 2.5f); }
}
void Stop::mouseDown(const juce::MouseEvent &e) { if (e.mods.isPopupMenu()) { swtd::MidiLearn::showMenuFor(*this, panel.proc.param(SOUND)); return; } panel.choose(sound); }

/* ---- the church. two pictures, every pipe silent and every pipe speaking; each column takes its own mixture of them */
void Nave::fit(int wd, int h)
{
    pics::each(2, [&](int i) { (i ? speak : night) = pics::sized(i ? "speak_jpg" : "night_jpg", wd, h); });
    const float s = (float)wd / 1400.0f; a.assign((size_t)wd, 0); b = a; w.assign((size_t)(wd * h), 255); auto soft = [](float e) { e = juce::jlimit(0.0f, 1.0f, e); return e * e * (3 - 2 * e); };
    /* the pipe of every column and the nearer neighbour. at the mouths the border between two pipes is sharp (only the one that speaks glows), above and below their light runs into one another */
    for (int x = 0; x < wd; x++) {
        const float u = ((float)x + 0.5f) / s; int i = 0; auto edge = [](int k) { return (PIPES[k].x + PIPES[k].r + PIPES[k + 1].x - PIPES[k + 1].r) * 0.5f; }; while (i < 60 && u > edge(i)) i++;
        const float l = i > 0 ? u - edge(i - 1) : 1e6f, r = i < 60 ? edge(i) - u : 1e6f, d = juce::jmin(l, r); const int n = l < r ? i - 1 : i + 1; a[(size_t)x] = (uint8_t)i; b[(size_t)x] = (uint8_t)n; const auto &p = PIPES[i], &q = PIPES[n];
        for (int y = 0; y < h; y++) { const float v = ((float)y + 0.5f) / s, away = juce::jmin(std::abs(v - p.mouth), std::abs(v - q.mouth)), wide = 3 + (juce::jmin(p.r, q.r) * 2.0f + 6) * soft((away - 9) / 34); w[(size_t)(y * wd + x)] = (uint8_t)(255 * soft(d / wide + 0.5f)); } }
    warm.assign((size_t)(wd * h), 0); for (int j = 0; j < 6; j++) {      /* how far the light of two candles reaches */
        const float *p = CANDLES[2 * j], *q = CANDLES[2 * j + 1], mx = (p[0] + q[0]) * 0.5f, my = (p[1] + q[1]) * 0.5f; auto f = [&](const float *c, float x, float y) { return std::exp(-((x - c[0]) * (x - c[0]) + (y - c[1]) * (y - c[1])) / (2 * 40.0f * 40.0f)); };
        for (int y = juce::jmax(0, (int)((my - 95) * s)); y < juce::jmin(h, (int)((my + 95) * s)); y++) for (int x = juce::jmax(0, (int)((mx - 110) * s)); x < juce::jmin(wd, (int)((mx + 110) * s)); x++) {
            const float u = (float)x / s, v = (float)y / s, e = juce::jmax(std::abs(u - mx) / 110, std::abs(v - my) / 95); warm[(size_t)(y * wd + x)] = (uint8_t)juce::jlimit(0.0f, 255.0f, 150 * (f(p, u, v) + f(q, u, v)) * juce::jlimit(0.0f, 1.0f, (1 - e) * 4)); } }
    out = juce::Image(juce::Image::RGB, wd, h, false, juce::SoftwareImageType()); draw({ 0, 0, wd, h }); repaint();
    if (!spark.isValid()) { spark = juce::Image(juce::Image::ARGB, 32, 32, true, juce::SoftwareImageType()); juce::Graphics g(spark); juce::ColourGradient q(Colour(0xffffe2b0), 16, 16, Colour(0x00ff9030), 32, 16, true); q.addColour(0.16, Colour(0xe0ffc070)); q.addColour(0.42, Colour(0x40ff9a3c)); g.setGradientFill(q); g.fillAll(); }
}
int Nave::who(juce::Point<int> p) const
{
    if (a.empty() || !getLocalBounds().contains(p)) return -1;
    const auto &q = PIPES[a[(size_t)juce::jlimit(0, (int)a.size() - 1, p.x * (int)a.size() / getWidth())]]; const float x = (float)p.x * 1400 / (float)getWidth(), y = (float)p.y * 576 / (float)getHeight(); return y > q.top - 4 && y < q.foot && std::abs(x - q.x) < q.r + 2 ? q.key : -1;
}
void Nave::mouseMove(const juce::MouseEvent &e) { setMouseCursor(who(e.getPosition()) >= 0 ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor); }
void Nave::touch(juce::Point<int> p) { const int k = who(p); if (k == held) return; held = k; panel.proc.touch(k); if (k >= 0) panel.say(juce::MidiMessage::getMidiNoteName(k, true, true, 3), 900); }
void Nave::mouseDown(const juce::MouseEvent &e) { if (!e.mods.isPopupMenu()) touch(e.getPosition()); }
void Nave::mouseDrag(const juce::MouseEvent &e) { if (!e.mods.isPopupMenu()) touch(e.getPosition()); }
void Nave::mouseUp(const juce::MouseEvent &) { held = -1; panel.proc.touch(-1); }
void Nave::step(float dt)
{
    if (!out.isValid()) return;
    const int wd = out.getWidth(), h = out.getHeight(); const float s = (float)wd / 1400.0f, back = (float)getWidth() / (float)wd; time += dt; juce::RectangleList<int> dirty; bool want[128] {}; for (int k = 0; k < 128; k++) if (panel.proc.speaks(k)) want[pipeOf(k)] = true;
    for (int i = 0; i < 61; i++) {
        const auto &p = PIPES[i]; const float to = want[p.key] ? 1.0f : 0.0f; float &v = glow[i]; v += (to - v) * (1 - std::exp(-dt * (to > v ? 20.0f : 7.0f))); if (std::abs(v - to) < 0.004f) v = to;
        if (std::abs(v - drawn[i]) > 0.012f || (v == to && v != drawn[i])) { drawn[i] = v; const float l = i ? PIPES[i - 1].x - 2 : 0, r = i < 60 ? PIPES[i + 1].x + 2 : 1400; dirty.add(juce::Rectangle<int>::leftTopRightBottom(juce::jmax(0, (int)(l * s)), 0, juce::jmin(wd, (int)(r * s) + 1), h)); }
        if (v > 0.3f && dust.size() < 90) { due[i] += dt * 6 * v; if (due[i] > 1) { due[i] -= 0.6f + 0.8f * rnd.nextFloat(); auto z = [this] { return rnd.nextFloat(); }; dust.push_back({ p.x + (z() * 2 - 1) * p.r * 1.1f, p.mouth - 4, z() * 10 - 5, -22 - 38 * z(), 0, 1.6f + 2 * z(), 0.5f + 0.6f * z(), 6.28f * z() }); } }
    }
    if ((wax += dt) > 0.07f) {      /* the candles: slow, small, fifteen times a second at most */
        wax = 0; for (int j = 0; j < 6; j++) { const float t = time, f = (float)j; flame[j] = 0.5f * std::sin(t * 5.3f + f * 1.7f) + 0.3f * std::sin(t * 9.1f + f * 2.9f) + 0.4f * std::sin(t * 2.3f + f); const float mx = (CANDLES[2 * j][0] + CANDLES[2 * j + 1][0]) * 0.5f, my = (CANDLES[2 * j][1] + CANDLES[2 * j + 1][1]) * 0.5f;
            dirty.add(juce::Rectangle<int>::leftTopRightBottom((int)((mx - 110) * s), (int)((my - 95) * s), (int)((mx + 110) * s) + 1, (int)((my + 95) * s) + 1).getIntersection(out.getBounds())); } }
    dirty.consolidate(); for (auto &q : dirty) if (!q.isEmpty()) { draw(q); repaint((q.toFloat() * back).getSmallestIntegerContainer().expanded(1)); }
    auto box = [](const Mote &m) { return juce::Rectangle<float>(24, 24).withCentre({ m.x, m.y }).getSmallestIntegerContainer(); };
    for (auto &m : dust) { repaint(box(m)); m.t += dt; m.x += (m.vx + 7 * std::sin(m.t * 2 + m.wob)) * dt; m.y += m.vy * dt; m.vy *= 1 - 0.35f * dt; repaint(box(m)); }
    dust.erase(std::remove_if(dust.begin(), dust.end(), [](const Mote &m) { return m.t > m.life || m.y < 6; }), dust.end());
}
void Nave::draw(juce::Rectangle<int> q)
{
    const int wd = out.getWidth(); q = q.getIntersection(out.getBounds()); if (q.isEmpty()) return;
    std::vector<int> one0((size_t)q.getWidth()), two0((size_t)q.getWidth()), fl((size_t)q.getWidth()); auto lit = [this](int i) { return juce::roundToInt(256 * std::pow(drawn[i], 0.7f)); };
    for (int x = 0; x < q.getWidth(); x++) { const size_t c = (size_t)(x + q.getX()); one0[(size_t)x] = lit(a[c]); two0[(size_t)x] = lit(b[c]); fl[(size_t)x] = juce::roundToInt(26 * flame[juce::jlimit(0, 5, (int)((float)c * 6 / (float)wd))]); }
    juce::Image::BitmapData o(out, q.getX(), q.getY(), q.getWidth(), q.getHeight(), juce::Image::BitmapData::writeOnly);
    for (int y = 0; y < q.getHeight(); y++) {
        const size_t s = (size_t)((y + q.getY()) * wd + q.getX()); const uint8_t *n = &night.p[s * 3], *v = &speak.p[s * 3], *c = &warm[s], *f = &w[s]; uint8_t *d = o.getLinePointer(y);
        for (int x = 0; x < q.getWidth(); x++, n += 3, v += 3, c++, f++, d += o.pixelStride) {
            const int m = (one0[(size_t)x] * *f + two0[(size_t)x] * (255 - *f)) / 255, L = 256 + ((fl[(size_t)x] * *c) >> 8); auto one = [&](int k) { return (uint8_t)juce::jlimit(0, 255, ((n[k] * 256 + (v[k] - n[k]) * m) >> 8) * L >> 8); };
            d[juce::PixelRGB::indexR] = one(0); d[juce::PixelRGB::indexG] = one(1); d[juce::PixelRGB::indexB] = one(2); } }
}
void Nave::paint(juce::Graphics &g)
{
    if (!out.isValid()) { g.fillAll(Colour(0xff0a0806)); return; }
    g.setImageResamplingQuality(juce::Graphics::mediumResamplingQuality); g.drawImage(out, getLocalBounds().toFloat());
    if (dust.empty()) return;
    juce::Graphics::ScopedSaveState keep(g); g.reduceClipRegion(getLocalBounds().reduced(4));
    for (auto &m : dust) { const float k = std::pow(std::sin(juce::MathConstants<float>::pi * juce::jlimit(0.0f, 1.0f, m.t / m.life)), 0.8f) * (0.7f + 0.3f * std::sin(m.t * 9 + m.wob)), z = 9 * m.size; if (k <= 0) continue; g.setOpacity(0.9f * k); g.drawImage(spark, juce::Rectangle<float>(2 * z, 2 * z).withCentre({ m.x, m.y })); }
}

Panel::Panel(HeilandzackProcessor &p) : proc(p), window(*this)
{
    setSize(W, H); setOpaque(true);
    { const auto m = pics::data("BarlowSemiBold_ttf"); face = juce::Typeface::createSystemTypefaceFor(m.getData(), m.getSize()); }
    window.setBounds(WINDOW); addAndMakeVisible(window);
    for (int i = 0; i < NSOUNDS; i++) { auto *q = stops.add(new Stop(*this, i)); q->setBounds(col(i) + 7 - STOP / 2, YK + 7 - STOP / 2, STOP, STOP); addAndMakeVisible(q); }
    for (int i = 0; i < 8; i++) { auto *q = controls.add(new Control(*this, rowK[i])); q->setBounds(col(i + NSOUNDS) + 7 - KNOB / 2, YK + 7 - KNOB / 2, KNOB, KNOB); addAndMakeVisible(q); }
    help.withManual(kManual, "HEILANDZACK"); help.setBounds(246, 647, 28, 28); addAndMakeVisible(help); kofi.setBounds(281, 647, 28, 28); addAndMakeVisible(kofi);
    tag = pics::load("swtdr34mztag_png");
    entry.setBounds(NAME.reduced(2, 2)); entry.setFont(juce::Font(juce::FontOptions(face)).withHeight(20)); entry.setJustification(juce::Justification::centred); entry.setInputRestrictions(24); entry.setSelectAllWhenFocused(true); entry.setTextToShowWhenEmpty("NAME", AMBER.withAlpha(0.4f));
    entry.setColour(juce::TextEditor::backgroundColourId, Colour(0xff17100a)); entry.setColour(juce::TextEditor::outlineColourId, AMBER.withAlpha(0.5f)); entry.setColour(juce::TextEditor::focusedOutlineColourId, AMBER); entry.setColour(juce::TextEditor::textColourId, INK); entry.setColour(juce::TextEditor::highlightColourId, AMBER.withAlpha(0.35f)); entry.setColour(juce::TextEditor::highlightedTextColourId, juce::Colours::white);
    entry.onReturnKey = [this] { done(true); }; entry.onEscapeKey = [this] { done(false); }; addChildComponent(entry);
    startTimerHz(60);
}
/* a section: the knobs under its name, the name itself is the click */
std::vector<szoom::Section> Panel::sections()
{
    std::vector<szoom::Section> v; const float w = 1400.0f / 13;
    for (auto q : { std::pair<int, int> { 0, 4 }, { 5, 8 }, { 9, 10 }, { 11, 12 } }) {
        const float x = 50 + w * (float)q.first, wide = w * (float)(q.second - q.first + 1);
        v.push_back({ { x + 2, 722, wide - 4, 194 }, juce::Rectangle<float>(x, 722, wide, 26).withSizeKeepingCentre(116, 26) }); }
    return v;
}
void Panel::fit(double s, double near)
{
    auto at = [s](int v) { return juce::jmax(1, juce::roundToInt(v * s)); }; bool changed = zoomed != (near > 0); zoomed = near > 0; near = juce::jmin(near, 2.0);
    if (std::abs(s - plain.px) > 1e-4) { window.fit(at(WINDOW.getWidth()), at(WINDOW.getHeight())); make(plain, s); changed = true; }
    if (zoomed && near <= s) near = s;
    if (zoomed && std::abs(near - closer.px) > 1e-4) { make(closer, near); changed = true; }
    if (changed) repaint();
}
void Panel::make(Look &l, double s)
{
    auto at = [s](int v) { return juce::jmax(1, juce::roundToInt(v * s)); }; l.px = s; auto &knob = l.knob;
    l.back = pics::image(pics::sized("panel_jpg", at(W), at(H)));
    const int knobSize = l.knobSize = at(KNOB); knob.clear(); for (int i = 0; i < FRAMES; i++) knob.emplace_back(juce::Image::ARGB, knobSize, knobSize, true, juce::SoftwareImageType());
    { l.stopSize = at(STOP); const auto im = pics::load("stops_png").convertedToFormat(juce::Image::ARGB); const juce::Image::BitmapData r(im, juce::Image::BitmapData::readOnly); const int q = im.getHeight() / 2;
      for (int i = 0; i < 10; i++) { juce::Image to(juce::Image::ARGB, l.stopSize, l.stopSize, true, juce::SoftwareImageType()); juce::Image::BitmapData d(to, juce::Image::BitmapData::writeOnly); std::vector<uint8_t> t((size_t)(l.stopSize * l.stopSize * 4));
          pics::scale(r.getPixelPointer(i % 5 * q, i / 5 * q), q, q, r.lineStride, t.data(), l.stopSize, l.stopSize, 4); for (int y = 0; y < l.stopSize; y++) std::memcpy(d.getLinePointer(y), &t[(size_t)(y * l.stopSize * 4)], (size_t)(l.stopSize * 4)); l.stop[i % 5][i / 5] = to; } }
    const auto sheet = pics::unpack(pics::load("knobs_jpg")), mask = pics::unpack(pics::load("knobs_alpha_png")); const int q = mask.w;
    auto put = [&](const std::vector<uint8_t> &src, int from, juce::Image &to) {      /* RGBA, premultiplied, scaled */
        std::vector<uint8_t> r((size_t)(to.getWidth() * to.getHeight() * 4)); pics::scale(src.data(), from, from, from * 4, r.data(), to.getWidth(), to.getHeight(), 4);
        juce::Image::BitmapData b(to, juce::Image::BitmapData::writeOnly); const uint8_t *c = r.data();
        for (int y = 0; y < to.getHeight(); y++) for (int x = 0; x < to.getWidth(); x++, c += 4) ((juce::PixelARGB *)b.getPixelPointer(x, y))->setARGB(c[3], juce::jmin(c[0], c[3]), juce::jmin(c[1], c[3]), juce::jmin(c[2], c[3]));
    };
    pics::each(FRAMES, [&](int i) {
        std::vector<uint8_t> t((size_t)(q * q * 4)); const int ox = i % 12 * q, oy = i / 12 * q;
        for (int y = 0; y < q; y++) for (int x = 0; x < q; x++) { const uint8_t *c = &sheet.p[(size_t)(((oy + y) * sheet.w + ox + x) * 3)]; uint8_t *o = &t[(size_t)((y * q + x) * 4)]; const int a = mask.p[(size_t)((y * q + x) * 3)]; for (int k = 0; k < 3; k++) o[k] = (uint8_t)(c[k] * a / 255); o[3] = (uint8_t)a; }
        put(t, q, knob[(size_t)i]);
    });
}
void Panel::paint(juce::Graphics &g)
{
    if (const auto &back = look().back; back.isValid()) g.drawImage(back, getLocalBounds().toFloat()); else g.fillAll(Colour(0xff0b0a0a));
    { const juce::Rectangle<float> m(71, 645, 242, 32); g.setGradientFill(juce::ColourGradient(Colour(0xff131211), m.getCentreX(), m.getCentreY(), Colour(0xff080808), m.getX(), m.getY(), true)); g.fillRoundedRectangle(m, 4); }
    if (tag.isValid()) { g.setOpacity(0.86f); g.drawImage(tag, juce::Rectangle<float>(80, 649, 156, 24), juce::RectanglePlacement::centred); g.setOpacity(1.0f); }
    const auto r = DISPLAY.toFloat(); g.setGradientFill(juce::ColourGradient(Colour(0xff151107), r.getCentreX(), r.getCentreY(), Colour(0xff080604), r.getX(), r.getY(), true)); g.fillRoundedRectangle(r, 4);
    const juce::String t = shown >= 0 ? juce::String(DEF[shown].name) + "   " + shownAs(shown, proc.value(shown)) : note.isNotEmpty() ? note : soundName();
    { auto f = juce::Font(juce::FontOptions(face)).withHeight(21).withExtraKerningFactor(0.06f); const float w = juce::GlyphArrangement::getStringWidth(f, t), room = (float)NAME.getWidth() - 8; if (w > room) f = f.withHeight(juce::jmax(12.0f, 21 * room / w)); g.setFont(f); }
    for (int i = 0; i < 8; i++) { const float a = (float)i * juce::MathConstants<float>::pi / 4; g.setColour(AMBER.withAlpha(0.055f)); g.drawText(t, NAME.toFloat().translated(2.2f * std::cos(a), 2.2f * std::sin(a)), juce::Justification::centred, false); }
    g.setColour(INK); g.drawText(t, NAME, juce::Justification::centred, false);
    auto arrow = [&](juce::Rectangle<int> b, float d) { const auto c = b.getCentre().toFloat(); juce::Path p; p.addTriangle(c.x - d * 4, c.y - 7, c.x - d * 4, c.y + 7, c.x + d * 7, c.y); g.setColour(AMBER.withAlpha(0.9f)); g.fillPath(p); };
    arrow(PREV, -1); arrow(NEXT, 1);
    g.setColour(AMBER.withAlpha(0.8f)); g.setFont(juce::Font(juce::FontOptions(face)).withHeight(14).withExtraKerningFactor(0.06f)); g.drawText(entry.isVisible() ? "OK" : "SAVE", SAVE, juce::Justification::centred, false); g.drawRoundedRectangle(SAVE.toFloat().withSizeKeepingCentre(46, 20), 4, 1.0f);
    { juce::Graphics::ScopedSaveState s(g); juce::Path c; c.addRoundedRectangle(r, 4); g.reduceClipRegion(c); g.setGradientFill(juce::ColourGradient(juce::Colours::white.withAlpha(0.10f), r.getX() + 60, r.getY(), juce::Colours::transparentWhite, r.getX() + 90, r.getBottom() + 6, false)); g.fillRect(r); }
}
void Panel::show(int p) { shown = p; repaint(DISPLAY.expanded(2)); }
void Panel::say(const juce::String &t, double ms) { note = t; noteEnd = juce::Time::getMillisecondCounterHiRes() + ms; repaint(DISPLAY.expanded(2)); }
void Panel::choose(int i) { auto *p = proc.param(SOUND); const float to = p->convertTo0to1((float)i); if (std::abs(to - p->getValue()) > 1e-6f) { swtd::gestureTouch(this, p); p->setValueNotifyingHost(to); } say(SOUNDNAME[i]); }
/* the row: the built-in sounds, then the player's own */
void Panel::step(int d)
{
    done(false); const auto own = userpresets::names(); const int f = proc.getNumPrograms(), n = f + own.size(); const auto u = proc.userName(); const int at = u.isNotEmpty() && own.contains(u) ? f + own.indexOf(u) : proc.program.load(), to = (at + d + n) % n;
    if (to < f) proc.setCurrentProgram(to); else userpresets::load(proc, own[to - f]);
}
void Panel::askName() { entry.setText(proc.userName(), false); entry.setVisible(true); entry.grabKeyboardFocus(); repaint(DISPLAY); }
void Panel::done(bool keep)
{
    if (!entry.isVisible()) return;
    const auto t = entry.getText(); if (keep && t.trim().isEmpty()) return;
    entry.setVisible(false); repaint(DISPLAY);
    if (keep) { note = userpresets::save(proc, t, proc.userName()).isNotEmpty() ? "SAVED" : "NOT SAVED"; noteEnd = juce::Time::getMillisecondCounterHiRes() + 1300; }
}
void Panel::menu()
{
    enum { ASK = 1, OVER, DEL, OPEN, FACTORY = 100, OWN = 1000 }; const auto u = proc.userName(); const auto own = userpresets::names(); juce::PopupMenu m;
    for (int i = 0; i < proc.getNumPrograms(); i++) m.addItem(FACTORY + i, proc.getProgramName(i), true, u.isEmpty() && i == proc.program);
    if (!own.isEmpty()) { m.addSectionHeader("YOUR SOUNDS"); for (int i = 0; i < own.size(); i++) m.addItem(OWN + i, own[i], true, own[i] == u); }
    m.addSeparator(); if (u.isNotEmpty()) m.addItem(OVER, "Save \"" + u + "\""); m.addItem(ASK, "Save as..."); if (u.isNotEmpty() && own.contains(u)) { juce::PopupMenu d; d.addItem(DEL, "Yes, delete it"); m.addSubMenu("Delete \"" + u + "\"", d); } m.addItem(OPEN, "Open the folder");
    juce::Component::SafePointer<Panel> me(this);
    m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this).withTargetScreenArea(localAreaToGlobal(DISPLAY)), [me, own, u](int r) {
        if (me == nullptr || r == 0) return;
        auto &p = me->proc;
        if (r >= OWN) userpresets::load(p, own[r - OWN]);
        else if (r >= FACTORY) p.setCurrentProgram(r - FACTORY);
        else if (r == ASK) me->askName();
        else if (r == OVER) { me->note = userpresets::save(p, u, u).isNotEmpty() ? "SAVED" : "NOT SAVED"; me->noteEnd = juce::Time::getMillisecondCounterHiRes() + 1300; me->repaint(DISPLAY); }
        else if (r == DEL) { userpresets::file(u).moveToTrash(); p.setCurrentProgram(p.program); }
        else if (r == OPEN) { userpresets::folder().createDirectory(); userpresets::folder().startAsProcess(); }
    });
}
juce::String Panel::at(juce::Point<int> p) const { return SAVE.contains(p) ? "SAVE" : NAME.contains(p) ? "THE DISPLAY" : ""; }
void Panel::mouseDown(const juce::MouseEvent &e)
{
    const auto at = e.getPosition();
    if (SAVE.contains(at)) { if (entry.isVisible()) done(true); else askName(); }
    else if (PREV.contains(at)) step(-1);
    else if (NEXT.contains(at)) step(1);
    else if (DISPLAY.contains(at)) menu();
    else done(false);
}
void Help::paint(juce::Graphics &g)
{
    const auto c = getLocalBounds().toFloat().reduced(1); const bool over = isMouseOver();
    g.setColour(Colour(0xff0b1012).withAlpha(over ? 1.0f : 0.85f)); g.fillEllipse(c); g.setColour(Colour(0xffffbe5c).withAlpha(over ? 1.0f : 0.8f)); g.drawEllipse(c.reduced(0.6f), 1.2f);
    g.setFont(juce::Font(juce::FontOptions(c.getWidth() * 0.68f, juce::Font::bold))); g.drawText("?", c.translated(0, -0.3f), juce::Justification::centred);
}
void Panel::tick(float dt)
{
    window.step(dt); for (auto *k : stops) k->tick(dt);
    for (auto *c : controls) { auto *p = proc.param(c->param); if (std::abs(p->getValue() - c->drawn) > 1e-5f) { c->repaint(); if (c->param == shown) repaint(DISPLAY); } else if (proc.midiLearn.isLearning(p->getParameterIndex())) c->repaint(); }
    if (note.isNotEmpty() && juce::Time::getMillisecondCounterHiRes() > noteEnd) { note = {}; repaint(DISPLAY); }
    if (seen != soundName()) { seen = soundName(); repaint(DISPLAY); }
}
void Panel::timerCallback() { const double now = juce::Time::getMillisecondCounterHiRes(); const float dt = last > 0 ? (float)juce::jlimit(0.001, 0.05, (now - last) * 0.001) : 0.016f; last = now; tick(dt); }

HeilandzackEditor::HeilandzackEditor(HeilandzackProcessor &p) : AudioProcessorEditor(p), panel(p), zoom(*this, panel, Panel::W, Panel::H, Colour(0xffffbe5c), Colour(0xffffbe5c)), proc(p)
{
    addAndMakeVisible(panel); zoom.setSections(Panel::sections());
    setResizable(true, true); setResizeLimits(Panel::W * 2 / 5, Panel::H * 2 / 5, Panel::W * 2, Panel::H * 2); getConstrainer()->setFixedAspectRatio((double)Panel::W / Panel::H);
    const bool kept = proc.uiScale > 0.1; double s = kept ? proc.uiScale : winsize::last(0);
    if (auto *d = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay()) { const auto a = d->userArea; const double part = s > 0.1 ? 0.92 : 0.70, most = juce::jmin(a.getWidth() * part / Panel::W, a.getHeight() * part / Panel::H); s = s > 0.1 ? juce::jmin(s, most) : juce::jmin(1.0, most); }
    if (s <= 0.1) s = 0.8;
    s = juce::jlimit(0.4, 2.0, s); setSize(juce::roundToInt(Panel::W * s), juce::roundToInt(Panel::H * s)); ready = true; sharp();
    tips = std::make_unique<swtd::Tips>(this, "heilandzack", kTips);
    tips->setFinder([this](juce::Component &c, juce::Point<int> at) {
        swtd::Found f; if (auto *k = dynamic_cast<hz_ui::Control *>(&c)) { f.param = proc.param(k->param); f.label = DEF[k->param].name; }
        else if (auto *b = dynamic_cast<hz_ui::Stop *>(&c)) { f.param = proc.param(SOUND); f.label = SOUNDNAME[b->sound]; }
        else if (&c == &panel.window) f.label = "THE CHURCH";
        else if (&c == &panel) f.label = panel.at(at);
        return f; });
    values = std::make_unique<swtd::ValueEntry>(this, *tips);
    welcome::firstRun("HEILANDZACK", false);
    if (welcome::pending("HEILANDZACK")) {
        welcome::Card::Info i; i.plugin = "HEILANDZACK"; i.title = "Heilandzack"; i.signature = { "SILENT NIGHT", "MIDNIGHT MASS", "HALLELUJAH" }; i.glow = Colour(0xffffbe5c);
        card = std::make_unique<welcome::Card>(i); card->onClose = [me = juce::Component::SafePointer<HeilandzackEditor>(this)] { if (me != nullptr) me->card.reset(); }; addAndMakeVisible(*card); card->setBounds(getLocalBounds());
    }
}
HeilandzackEditor::~HeilandzackEditor() { stopTimer(); if (proc.uiScale > 0.1) winsize::remember(proc.uiScale); }
double HeilandzackEditor::wanted() const
{
    double screen = 1; if (auto *d = juce::Desktop::getInstance().getDisplays().getDisplayForRect(getScreenBounds())) screen = d->scale;
    return juce::jlimit(0.3, 2.5, (double)getWidth() / Panel::W * screen * (double)juce::jmax(0.1f, juce::Component::getApproximateScaleFactorForComponent(this)));
}
void HeilandzackEditor::timerCallback()      /* also when the window moves to a screen with other pixels */
{
    const double s = wanted(), near = zoom.zoomedSection() < 0 ? 0.0 : s * panel.getTransform().mat00 * Panel::W / juce::jmax(1, getWidth());
    if (std::abs(near - nearBefore) < 1e-4) panel.fit(s, near);      /* (under way to a section: wait) */
    nearBefore = near; startTimer(150);
}
void HeilandzackEditor::resized()
{
    const float s = (float)getWidth() / (float)Panel::W; panel.setTopLeftPosition(0, 0); zoom.resized(); if (card != nullptr) card->setBounds(getLocalBounds());
    if (ready) { proc.uiScale = s; startTimer(160); }       /* while it is drawn larger the pictures only stretch */
}
