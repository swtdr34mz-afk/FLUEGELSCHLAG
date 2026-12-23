/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz (FLUEGELSCHLAG) */
#include "PluginEditor.h"
#include "SwtdGesture.h"
#include "WindowSize.h"
#include "UserPresets.h"
#include "TipsText.h"
#include "ManualText.h"
using namespace fs_ui; using namespace fs; using juce::Colour;

/* the layout is that of tools/design/front.py */
namespace {
const Colour AMBER(0xffffa53c);
constexpr int YK = 700, FRAMES = 96, KNOB = 124;
int bx(int i) { return 112 + 116 * i; }      /* VOL .. COLOUR stand in one row, in the order of the parameters */
const juce::Rectangle<int> WINDOW(50, 40, 1400, 440), DISPLAY(1083, 534, 350, 32), PREV(1083, 534, 40, 32), NEXT(1393, 534, 40, 32), SAVE(1339, 534, 52, 32), NAME(1123, 534, 214, 32);
constexpr float EYE[2] = { 524, 976 }, EYEY = 550;
/* a jewel lamp, lit by a (0..1) */
void glowing(juce::Graphics &g, juce::Point<float> at, float a)
{
    auto ring = [&](float rad, Colour c, float k) { juce::ColourGradient q(c.withAlpha(k), at.x, at.y, c.withAlpha(0.0f), at.x + rad, at.y, true); q.addColour(0.45, c.withAlpha(k * 0.42f)); q.addColour(0.72, c.withAlpha(k * 0.10f)); g.setGradientFill(q); g.fillEllipse(at.x - rad, at.y - rad, 2 * rad, 2 * rad); };
    ring(25, Colour(0xffff8a1e), 0.42f * a); ring(10.5f, Colour(0xffff9a2a), 0.95f * a); ring(6.5f, Colour(0xffffe2a4), 0.95f * a);
}
/* a square picture made for the screen's pixels, put exactly on them (while the window is being resized it only stretches) */
void exact(juce::Graphics &g, const juce::Image &im, const juce::Component &c)
{
    const float s = g.getInternalContext().getPhysicalPixelScaleFactor(), unit = (float)c.getWidth(); g.setOpacity(1.0f);
    auto snap = [s](int v) { const float at = (float)v * s; return (std::round(at) - at) / s; };
    if (std::abs((float)im.getWidth() - unit * s) < 1.0f) g.drawImageTransformed(im, juce::AffineTransform::scale(1.0f / s).translated(snap(c.getX()), snap(c.getY())));
    else g.drawImageTransformed(im, juce::AffineTransform::scale(unit / (float)im.getWidth()));
}
}

Control::Control(Panel &p, int pr) : param(pr), lamp(pr == CLEANUP || pr == SAG), panel(p), shade(0.93f + 0.13f * (float)((pr * 37 + 11) % 26) / 25.0f)
{
    setMouseCursor(lamp ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::UpDownResizeCursor);
    setTitle(juce::String(GROUP[pr]) + " " + DEF[pr].name);
}
bool Control::hitTest(int x, int y) { if (lamp) return getLocalBounds().contains(x, y); const float c = (float)getWidth() * 0.5f - 5.0f; return juce::Point<float>((float)x, (float)y).getDistanceFrom({ c, c }) < 45.0f; }
juce::String Control::text() const { return shownAs(param, panel.proc.value(param)); }
/* traces of use, each knob its own: hair-thin scratches and a dull thumb mark on the cap, turning with it; dust in the grip */
void Control::wear(int size)
{
    juce::Graphics g(made); const float s = (float)size / KNOB, c = (float)size * 0.5f - 5 * s, cap = 31.0f * s; juce::Random r(param * 7919 + 13); const float turn = juce::degreesToRadians(drawn * 270.0f - 135.0f);
    { juce::Graphics::ScopedSaveState keep(g); juce::Path round; round.addEllipse(c - cap, c - cap, 2 * cap, 2 * cap); g.reduceClipRegion(round); g.addTransform(juce::AffineTransform::rotation(turn, c, c));
      const float a = r.nextFloat() * 6.28f, d = cap * (0.25f + 0.4f * r.nextFloat()), mx = c + d * std::cos(a), my = c + d * std::sin(a), m = cap * (0.45f + 0.35f * r.nextFloat());
      g.setGradientFill(juce::ColourGradient(Colour(0xffb9ae9c).withAlpha(0.035f + 0.045f * r.nextFloat()), mx, my, Colour(0x00b9ae9c), mx + m, my, true)); g.fillEllipse(mx - m, my - m, 2 * m, 2 * m);
      for (int i = 1 + r.nextInt(3); i > 0; i--) { const float b = r.nextFloat() * 6.28f, e = cap * 0.9f * r.nextFloat(), x = c + e * std::cos(b), y = c + e * std::sin(b), w = r.nextFloat() * 6.28f, l = cap * (0.15f + 0.5f * r.nextFloat()); g.setColour((r.nextInt(3) ? juce::Colours::white : juce::Colours::black).withAlpha(0.10f + 0.16f * r.nextFloat())); g.drawLine(x, y, x + l * std::cos(w), y + l * std::sin(w), 0.55f * s); } }
    for (int i = 4 + r.nextInt(7); i > 0; i--) { const float b = r.nextFloat() * 6.28f + turn, e = (33.5f + 6 * r.nextFloat()) * s, q = (0.35f + 0.4f * r.nextFloat()) * s; g.setColour(Colour(0xffb8ab98).withAlpha(0.16f + 0.2f * r.nextFloat())); g.fillEllipse(c + e * std::cos(b) - q, c + e * std::sin(b) - q, 2 * q, 2 * q); }
}
void Control::paint(juce::Graphics &g)
{
    auto *pr = panel.proc.param(param); const float n = pr->getValue();
    if (lamp) {
        const bool left = param == SAG; drawn = n; const juce::Point<float> c(EYE[left ? 0 : 1] - (float)getX(), EYEY - (float)getY());
        if (n > 0.1f) glowing(g, c, left ? panel.light() : 0.85f); else { g.setColour(juce::Colours::black.withAlpha(0.45f)); g.fillEllipse(c.x - 10, c.y - 10, 20, 20); }
        const juce::Rectangle<float> t(left ? c.x + 20 : c.x - 110, c.y - 11, 90.0f, 22); g.setColour(Colour(0xffdcc394).withAlpha(n > 0.1f ? 1.0f : 0.55f)); g.setFont(juce::Font(juce::FontOptions(panel.face)).withHeight(16).withExtraKerningFactor(0.05f)); g.drawText(left ? "SAG" : "CLEAN UP", t, left ? juce::Justification::centredLeft : juce::Justification::centredRight, false);
    }
    else if (!panel.knob.empty()) {
        if (!made.isValid() || std::abs(n - drawn) > 1e-5f || madeFor != panel.knobSize) {      /* between two pictures of the turn: both, by their share */
            drawn = n; madeFor = panel.knobSize; const float p = n * (FRAMES - 1); const int a = juce::jlimit(0, FRAMES - 2, (int)p); const int m = juce::roundToInt((p - (float)a) * 256), u = juce::roundToInt(shade * 256);
            const auto &A = panel.knob[(size_t)a], &B = panel.knob[(size_t)a + 1];
            made = juce::Image(juce::Image::ARGB, madeFor, madeFor, false, juce::SoftwareImageType());
            { juce::Image::BitmapData o(made, juce::Image::BitmapData::writeOnly), x(A, juce::Image::BitmapData::readOnly), y(B, juce::Image::BitmapData::readOnly);
            for (int r = 0; r < madeFor; r++) { auto *d = o.getLinePointer(r); auto *s = x.getLinePointer(r); auto *t = y.getLinePointer(r);
                for (int c = 0; c < madeFor * 4; c += 4) { const int al = t[c + juce::PixelARGB::indexA]; for (int k = 0; k < 4; k++) { const int v = (s[c + k] * (256 - m) + t[c + k] * m) >> 8; d[c + k] = (uint8_t)(k == juce::PixelARGB::indexA ? v : juce::jmin(al, v * u >> 8)); } } } }
            wear(madeFor);
        }
        exact(g, made, *this);
    }
    if (panel.proc.midiLearn.isLearning(pr->getParameterIndex()) && lamp) { g.setColour(AMBER); g.drawRoundedRectangle(getLocalBounds().toFloat().reduced(2), 5, 2); }
    else if (panel.proc.midiLearn.isLearning(pr->getParameterIndex())) { const float c = (float)getWidth() * 0.5f - 5; g.setColour(AMBER); g.drawEllipse(c - 46, c - 46, 92, 92, 2.5f); }
}
void Control::mouseEnter(const juce::MouseEvent &) { panel.show(this); }
void Control::mouseExit(const juce::MouseEvent &) { if (!open) panel.show(nullptr); }
void Control::mouseDown(const juce::MouseEvent &e)
{
    auto *p = panel.proc.param(param);
    if (e.mods.isPopupMenu()) { swtd::MidiLearn::showMenuFor(*this, p); return; }
    if (e.mods.isCommandDown()) return;      /* (typing a value: swtd::ValueEntry) */
    start = p->getValue(); open = true; swtd::gestureBegin(p); panel.show(this);
    if (param == SAG) { const int v = (juce::roundToInt(start * 3) + 1) % 4; p->setValueNotifyingHost((float)v / 3.0f); winsize::keep("touch", v); }      /* it belongs to the keyboard: a new instance starts with it */
    else if (lamp) p->setValueNotifyingHost(start > 0.5f ? 0.0f : 1.0f);
}
void Control::mouseDrag(const juce::MouseEvent &e)
{
    if (!open || lamp) return;
    auto *p = panel.proc.param(param); const float v = juce::jlimit(0.0f, 1.0f, start - (float)e.getDistanceFromDragStartY() / (e.mods.isShiftDown() ? 1100.0f : 240.0f));
    const float to = p->convertTo0to1(p->convertFrom0to1(v)); if (std::abs(to - p->getValue()) > 1e-6f) p->setValueNotifyingHost(to);
}
void Control::mouseUp(const juce::MouseEvent &e)
{
    if (!open) return;
    open = false; auto *p = panel.proc.param(param);
    swtd::gestureEnd(p); if (!isMouseOver()) panel.show(nullptr);
}
void Control::mouseDoubleClick(const juce::MouseEvent &e)
{
    if (lamp || e.mods.isPopupMenu()) return;
    auto *p = panel.proc.param(param); swtd::gestureTouch(this, p); p->setValueNotifyingHost(p->getDefaultValue()); start = p->getValue();
}
void Control::mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &w)
{
    const int s = swtd::wheelSteps(this, w); if (s == 0 || lamp) return;
    auto *p = panel.proc.param(param); const float v = juce::jlimit(0.0f, 1.0f, p->getValue() + (float)s * 0.02f); if (std::abs(v - p->getValue()) < 1e-6f) return;
    swtd::gestureTouch(this, p); p->setValueNotifyingHost(v);
}

/* ---- the mechanics.  states: 0 rest, 1-3 the hammer rises, 4 it hits, 5-7 the strings swing wide .. narrow, 8 open and still, 9 the damper returns */
void Action::fit(int w, int h)
{
    pics::each(STATES, [&](int i) { state[i] = pics::sized("mech" + juce::String(i) + "_jpg", w, h); });
    out = pics::image(state[0]); first = true;
}
bool Action::still() const { for (auto &k : key) if (k.a != 0 || k.b != 0 || k.light > 0.002f) return false; return true; }
void Action::step(float dt)
{
    int from = fs::SHOWN, to = -1;
    for (int i = 0; i < fs::SHOWN; i++) {
        Key &k = key[i]; const int hits = panel.proc.strikes(i); const float level = juce::jlimit(0.0f, 1.0f, std::pow(panel.proc.level(i) * 2.2f, 0.5f));
        k.t += dt; k.gone += dt;
        if (first) k.seen = hits;
        if (hits != k.seen) { k.seen = hits; k.t = 0; k.open = true; k.swing = 1; }
        const bool lifted = panel.proc.open(i);
        if (k.open && !lifted && k.t > 0.07f) { k.open = false; k.gone = 0; }
        k.swing += (level - k.swing) * juce::jmin(1.0f, dt * 14);
        float p;                                                                             /* the place in the row of states */
        if (k.open && k.t < 0.034f) p = 2.0f + k.t / 0.017f;                                 /* the picture may not trail behind the sound */
        else if (k.open) p = juce::jlimit(5.0f, 8.0f, 5.0f + 3.0f * (1.0f - k.swing));
        else if (k.gone < 0.10f) p = 8.0f + k.gone / 0.05f;                                  /* 8 .. 9 .. (10 =) 0 */
        else p = 0;
        k.a = juce::jlimit(0, 9, (int)p); k.mix = p - (float)k.a; if (k.mix < 0.01f) k.mix = 0; k.b = (k.a + 1) % 10; if (k.mix == 0) k.b = k.a;
        const float shine = k.open ? 0.08f + 0.36f * k.swing : 0; k.light += (shine - k.light) * juce::jmin(1.0f, dt * (shine > k.light ? 40.0f : 9.0f)); if (k.light < 0.002f) k.light = 0;
        if (k.a != k.da || k.b != k.db || std::abs(k.mix - k.dmix) > 0.004f || std::abs(k.light - k.dlight) > 0.004f || (k.light == 0 && k.dlight > 0)) { k.da = k.a; k.db = k.b; k.dmix = k.mix; k.dlight = k.light; from = juce::jmin(from, i); to = juce::jmax(to, i); }
    }
    first = false;
    if (to >= 0) { draw(from, to); const float P = 1372.0f / 88.0f; const int x = (int)(14 + P * (float)from) - 4, x2 = (int)(14 + P * (float)(to + 1)) + 5; repaint(x, 0, x2 - x, getHeight()); }
}
/* the columns of these keys: each from its own two states, soft at the border to the neighbour */
void Action::draw(int from, int to)
{
    if (!out.isValid()) return;
    const int w = out.getWidth(), h = out.getHeight(); const float unit = (float)w / 1400.0f, P = 1372.0f / 88.0f * unit, x0 = 14 * unit;
    const int xa = juce::jlimit(0, w, (int)(x0 + P * ((float)from - 0.1f))), xb = juce::jlimit(0, w, (int)std::ceil(x0 + P * ((float)to + 1.1f)));
    if (xb <= xa) return;
    struct Col { const uint8_t *s[4]; int f[4], n, r, g, b, top; }; std::vector<Col> col((size_t)(xb - xa));
    for (int x = xa; x < xb; x++) {
        const float u = ((float)x + 0.5f - x0) / P - 0.5f; const int k0 = (int)std::floor(u); float m = juce::jlimit(0.0f, 1.0f, (u - (float)k0 - 0.5f) / 0.16f + 0.5f);
        Col &c = col[(size_t)(x - xa)]; c.n = 0; float f[4], gain = 0; const float mid = juce::jlimit(0.0f, 1.0f, (0.42f - std::abs(u - std::round(u))) / 0.12f);      /* light only on the strings and the hammer, not on the wood behind them */
        for (int j = 0; j < 2; j++) { const float part = j ? m : 1 - m; if (part <= 0) continue; const int i = k0 + j; const bool on = i >= 0 && i < fs::SHOWN; const Key &k = key[on ? i : 0]; const int a = on ? k.da : 0, b = on ? k.db : 0; const float mix = on ? k.dmix : 0;
            gain += part * (on ? k.dlight : 0);
            for (int q = 0; q < (mix > 0 ? 2 : 1); q++) { const uint8_t *s = &state[q ? b : a].p[(size_t)(x * 3)]; const float v = part * (q ? mix : 1 - mix); int e = 0; while (e < c.n && c.s[e] != s) e++; if (e == c.n) { c.s[c.n] = s; f[c.n++] = 0; } f[e] += v; } }
        for (int j = 0; j < c.n; j++) c.f[j] = juce::roundToInt(4096 * f[j]);
        gain *= mid; c.r = juce::roundToInt(256 * gain); c.g = juce::roundToInt(256 * 0.92f * gain); c.b = juce::roundToInt(256 * 0.72f * gain);
        const float pl = juce::jlimit(0.0f, 87.0f, std::round(u)) / 87.0f; c.top = (int)((218.0f - 0.7314f * 100.0f * (-0.46f + 2.72f * std::pow(1 - pl, 1.55f))) * unit);
    }
    juce::Image::BitmapData o(out, xa, 0, xb - xa, h, juce::Image::BitmapData::writeOnly);
    const int low = (int)(342 * unit), soft = juce::jmax(1, (int)(64 * unit)), edge = juce::jmax(1, (int)(8 * unit));
    for (int y = 0; y < h; y++) {
        const size_t at = (size_t)y * (size_t)w * 3; uint8_t *d = o.getLinePointer(y);
        for (const Col &c : col) { int r = 2048, g = 2048, b = 2048; for (int j = 0; j < c.n; j++) { const uint8_t *q = c.s[j] + at; r += q[0] * c.f[j]; g += q[1] * c.f[j]; b += q[2] * c.f[j]; }
            r >>= 12; g >>= 12; b >>= 12; if (c.r > 0 && y > c.top && y < low) { const int in = juce::jmin(256, (y - c.top) * 256 / soft, (low - y) * 256 / edge); r += r * (c.r * in >> 8) >> 8; g += g * (c.g * in >> 8) >> 8; b += b * (c.b * in >> 8) >> 8; }      /* the light comes and goes without an edge */
            d[juce::PixelRGB::indexR] = (uint8_t)juce::jmin(255, r); d[juce::PixelRGB::indexG] = (uint8_t)juce::jmin(255, g); d[juce::PixelRGB::indexB] = (uint8_t)juce::jmin(255, b); d += o.pixelStride; }
    }
}
void Action::paint(juce::Graphics &g)
{
    if (!out.isValid()) { g.fillAll(juce::Colours::black); return; }
    g.setImageResamplingQuality(juce::Graphics::mediumResamplingQuality);
    g.drawImage(out, getLocalBounds().toFloat());
}

Panel::Panel(FluegelschlagProcessor &p) : proc(p), action(*this)
{
    setSize(W, H); setOpaque(true);
    { const auto m = pics::data("BarlowSemiBold_ttf"); face = juce::Typeface::createSystemTypefaceFor(m.getData(), m.getSize()); }
    action.setBounds(WINDOW); addAndMakeVisible(action);
    for (int i = 0; i < 12; i++) { auto *c = controls.add(new Control(*this, i)); c->setBounds(bx(i) + 5 - KNOB / 2, YK + 5 - KNOB / 2, KNOB, KNOB); addAndMakeVisible(c); }
    { auto *c = controls.add(new Control(*this, SAG)); c->setBounds(496, 524, 90, 52); addAndMakeVisible(c); }
    { auto *c = controls.add(new Control(*this, CLEANUP)); c->setBounds(876, 524, 128, 52); addAndMakeVisible(c); }
    help.withManual(kManual, "FLUEGELSCHLAG"); help.setBounds(330, 536, 28, 28); addAndMakeVisible(help);
    kofi.setBounds(374, 536, 28, 28); addAndMakeVisible(kofi);
    tag = pics::load("swtdr34mztag_png");
    entry.setBounds(NAME.reduced(2, 3)); entry.setFont(juce::Font(juce::FontOptions(face)).withHeight(21)); entry.setJustification(juce::Justification::centred); entry.setInputRestrictions(24); entry.setSelectAllWhenFocused(true); entry.setTextToShowWhenEmpty("NAME", AMBER.withAlpha(0.75f));
    entry.setColour(juce::TextEditor::backgroundColourId, Colour(0xff1c1108)); entry.setColour(juce::TextEditor::outlineColourId, AMBER.withAlpha(0.5f)); entry.setColour(juce::TextEditor::focusedOutlineColourId, AMBER); entry.setColour(juce::TextEditor::textColourId, Colour(0xffffc271)); entry.setColour(juce::TextEditor::highlightColourId, AMBER.withAlpha(0.35f)); entry.setColour(juce::TextEditor::highlightedTextColourId, juce::Colours::white); entry.setColour(juce::CaretComponent::caretColourId, AMBER);
    entry.onReturnKey = [this] { done(true); }; entry.onEscapeKey = [this] { done(false); }; addChildComponent(entry);
    startTimerHz(60);
}
void Panel::fit(double s)
{
    if (std::abs(s - px) < 1e-4) return;
    px = s; auto at = [s](int v) { return juce::jmax(1, juce::roundToInt(v * s)); };
    action.fit(at(WINDOW.getWidth()), at(WINDOW.getHeight())); back = pics::image(pics::sized("panel_jpg", at(W), at(H)));
    knobSize = at(KNOB); knob.clear(); for (int i = 0; i < FRAMES; i++) knob.emplace_back(juce::Image::ARGB, knobSize, knobSize, true, juce::SoftwareImageType());
    const auto sheet = pics::unpack(pics::load("knobs_jpg")), mask = pics::unpack(pics::load("knobs_alpha_png")); const int q = mask.w;
    auto make = [&](const std::vector<uint8_t> &src, int from, juce::Image &to) {      /* RGBA, premultiplied, scaled */
        std::vector<uint8_t> r((size_t)(to.getWidth() * to.getHeight() * 4)); pics::scale(src.data(), from, from, from * 4, r.data(), to.getWidth(), to.getHeight(), 4);
        juce::Image::BitmapData b(to, juce::Image::BitmapData::writeOnly); const uint8_t *c = r.data();
        for (int y = 0; y < to.getHeight(); y++) for (int x = 0; x < to.getWidth(); x++, c += 4) ((juce::PixelARGB *)b.getPixelPointer(x, y))->setARGB(c[3], juce::jmin(c[0], c[3]), juce::jmin(c[1], c[3]), juce::jmin(c[2], c[3]));
    };
    pics::each(FRAMES, [&](int i) {
        std::vector<uint8_t> t((size_t)(q * q * 4)); const int ox = i % 12 * q, oy = i / 12 * q;
        for (int y = 0; y < q; y++) for (int x = 0; x < q; x++) { const uint8_t *c = &sheet.p[(size_t)(((oy + y) * sheet.w + ox + x) * 3)]; uint8_t *o = &t[(size_t)((y * q + x) * 4)]; const int a = mask.p[(size_t)((y * q + x) * 3)]; for (int k = 0; k < 3; k++) o[k] = (uint8_t)(c[k] * a / 255); o[3] = (uint8_t)a; }
        make(t, q, knob[(size_t)i]);
    });
    tagSmall = tag; { const int w = at(236), h = w * tag.getHeight() / juce::jmax(1, tag.getWidth()); while (tagSmall.getWidth() > 2 * w) tagSmall = tagSmall.rescaled(juce::jmax(w, tagSmall.getWidth() / 2), juce::jmax(h, tagSmall.getHeight() / 2), juce::Graphics::highResamplingQuality); if (tagSmall.getWidth() > w) tagSmall = tagSmall.rescaled(w, h, juce::Graphics::highResamplingQuality); }
    repaint();
}
void Panel::paint(juce::Graphics &g)
{
    if (back.isValid()) g.drawImage(back, getLocalBounds().toFloat()); else g.fillAll(juce::Colour(0xff0b0a0a));
    { const juce::Rectangle<float> m(67, 534, 350, 32); g.setGradientFill(juce::ColourGradient(Colour(0xff131110), m.getCentreX(), m.getCentreY(), Colour(0xff080707), m.getX(), m.getY(), true)); g.fillRoundedRectangle(m, 4); }
    if (tagSmall.isValid()) { g.setOpacity(0.86f); g.setImageResamplingQuality(juce::Graphics::highResamplingQuality); g.drawImage(tagSmall, juce::Rectangle<float>(80, 536, 236, 28), juce::RectanglePlacement::xLeft | juce::RectanglePlacement::yMid); }
    /* the display: amber behind glass */
    const auto r = DISPLAY.toFloat(); g.setGradientFill(juce::ColourGradient(Colour(0xff160d05), r.getCentreX(), r.getCentreY(), Colour(0xff080504), r.getX(), r.getY(), true)); g.fillRoundedRectangle(r, 4);
    const juce::String t = shown != nullptr ? juce::String(DEF[shown->param].name).toUpperCase() + "   " + shown->text() : note.isNotEmpty() ? note : soundName();
    { auto f = juce::Font(juce::FontOptions(face)).withHeight(22).withExtraKerningFactor(0.07f); const float w = juce::GlyphArrangement::getStringWidth(f, t), room = (float)NAME.getWidth() - 10; if (w > room) f = f.withHeight(juce::jmax(13.0f, 22 * room / w)); g.setFont(f); }      /* a long name of the player's gets smaller, never cut */
    for (int i = 0; i < 8; i++) { const float a = (float)i * juce::MathConstants<float>::pi / 4; g.setColour(AMBER.withAlpha(0.055f)); g.drawText(t, NAME.toFloat().translated(2.2f * std::cos(a), 2.2f * std::sin(a)), juce::Justification::centred, false); }
    g.setColour(Colour(0xffffc271)); g.drawText(t, NAME, juce::Justification::centred, false);
    auto arrow = [&](juce::Rectangle<int> b, float d) { const auto c = b.getCentre().toFloat(); juce::Path p; p.addTriangle(c.x - d * 4, c.y - 7, c.x - d * 4, c.y + 7, c.x + d * 7, c.y); g.setColour(AMBER.withAlpha(0.9f)); g.fillPath(p); };
    arrow(PREV, -1); arrow(NEXT, 1);
    g.setColour(AMBER.withAlpha(0.8f)); g.setFont(juce::Font(juce::FontOptions(face)).withHeight(14).withExtraKerningFactor(0.06f)); g.drawText(entry.isVisible() ? "OK" : "SAVE", SAVE, juce::Justification::centred, false); g.drawRoundedRectangle(SAVE.toFloat().withSizeKeepingCentre(48, 20), 4, 1.0f);
    { juce::Graphics::ScopedSaveState s(g); juce::Path c; c.addRoundedRectangle(r, 4); g.reduceClipRegion(c); g.setGradientFill(juce::ColourGradient(juce::Colours::white.withAlpha(0.10f), r.getX() + 60, r.getY(), juce::Colours::transparentWhite, r.getX() + 90, r.getBottom() + 6, false)); g.fillRect(r); }
}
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
    g.setColour(Colour(0xff0b1012).withAlpha(over ? 1.0f : 0.85f)); g.fillEllipse(c); g.setColour(Colour(0xffffb627).withAlpha(over ? 1.0f : 0.8f)); g.drawEllipse(c.reduced(0.6f), 1.2f);
    g.setFont(juce::Font(juce::FontOptions(c.getWidth() * 0.68f, juce::Font::bold))); g.drawText("?", c.translated(0, -0.3f), juce::Justification::centred);
}
void Panel::tick(float dt)
{
    action.step(dt);
    for (auto *c : controls) { auto *p = proc.param(c->param); if (std::abs(p->getValue() - c->drawn) > 1e-5f) { c->repaint(); if (c == shown) repaint(DISPLAY); } else if (proc.midiLearn.isLearning(p->getParameterIndex())) c->repaint(); }
    if (note.isNotEmpty() && juce::Time::getMillisecondCounterHiRes() > noteEnd) { note = {}; repaint(DISPLAY); }
    if (seen != soundName()) { seen = soundName(); repaint(DISPLAY); }
    float loud = 0; for (int i = 0; i < fs::SHOWN; i++) loud = juce::jmax(loud, proc.level(i)); loud = juce::jmin(1.0f, std::pow(loud * 1.5f, 0.5f)); glow += (loud - glow) * juce::jmin(1.0f, dt * 9);
    const float a = juce::jlimit(0.0f, 1.0f, 0.16f + 0.17f * proc.value(SAG) + 0.35f * glow);      /* the left lamp: how much SAG, breathing with the music */
    if (std::abs(a - lampLight) > 0.012f) { lampLight = a; for (auto *c : controls) if (c->param == SAG) c->repaint(); }
}
void Panel::timerCallback()
{
    const double now = juce::Time::getMillisecondCounterHiRes(); const float dt = last > 0 ? (float)juce::jlimit(0.001, 0.05, (now - last) * 0.001) : 0.016f; last = now; tick(dt);
}

FluegelschlagEditor::FluegelschlagEditor(FluegelschlagProcessor &p) : AudioProcessorEditor(p), panel(p), proc(p)
{
    addAndMakeVisible(panel);
    setResizable(true, true); setResizeLimits(Panel::W * 2 / 5, Panel::H * 2 / 5, Panel::W * 2, Panel::H * 2);
    getConstrainer()->setFixedAspectRatio((double)Panel::W / Panel::H);
    const bool kept = proc.uiScale > 0.1; double s = kept ? proc.uiScale : winsize::last(0);
    if (auto *d = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay()) { const auto a = d->userArea; const double part = s > 0.1 ? 0.92 : 0.72, most = juce::jmin(a.getWidth() * part / Panel::W, a.getHeight() * part / Panel::H); s = s > 0.1 ? juce::jmin(s, most) : juce::jmin(1.0, most); }
    if (s <= 0.1) s = 0.8;
    s = juce::jlimit(0.4, 2.0, s);
    setSize(juce::roundToInt(Panel::W * s), juce::roundToInt(Panel::H * s)); ready = true; sharp();
    tips = std::make_unique<swtd::Tips>(this, "fluegelschlag", kTips);
    tips->setFinder([this](juce::Component &c, juce::Point<int> at) {
        swtd::Found f; if (auto *k = dynamic_cast<Control *>(&c)) { f.param = proc.param(k->param); f.label = DEF[k->param].name; }
        else if (&c == &panel) f.label = panel.at(at);
        return f; });
    values = std::make_unique<swtd::ValueEntry>(this, *tips);
    welcome::firstRun("FLUEGELSCHLAG", false);
    if (welcome::pending("FLUEGELSCHLAG")) {
        welcome::Card::Info i; i.plugin = "FLUEGELSCHLAG"; i.title = juce::CharPointer_UTF8("FL\xc3\x9cGELSCHLAG"); i.signature = { "MOONLIGHT", "BLACK VELVET", "NEON RAIN" }; i.glow = Colour(0xffffa53c);
        card = std::make_unique<welcome::Card>(i); card->onClose = [me = juce::Component::SafePointer<FluegelschlagEditor>(this)] { if (me != nullptr) me->card.reset(); }; addAndMakeVisible(*card); card->setBounds(getLocalBounds());
    }
}
FluegelschlagEditor::~FluegelschlagEditor() { stopTimer(); if (proc.uiScale > 0.1) winsize::remember(proc.uiScale); }
double FluegelschlagEditor::wanted() const
{
    double screen = 1; if (auto *d = juce::Desktop::getInstance().getDisplays().getDisplayForRect(getScreenBounds())) screen = d->scale;
    return juce::jlimit(0.3, 2.5, (double)getWidth() / Panel::W * screen * (double)juce::jmax(0.1f, juce::Component::getApproximateScaleFactorForComponent(this)));
}
void FluegelschlagEditor::timerCallback() { panel.fit(wanted()); startTimer(700); }      /* also when the window moves to a screen with other pixels */
void FluegelschlagEditor::resized()
{
    const float s = (float)getWidth() / (float)Panel::W; panel.setTransform(juce::AffineTransform::scale(s)); panel.setTopLeftPosition(0, 0); if (card != nullptr) card->setBounds(getLocalBounds());
    if (ready) { proc.uiScale = s; startTimer(160); }       /* while it is drawn larger the pictures only stretch */
}
