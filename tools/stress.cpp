/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (BRUTKASTEN) */
/* The editor open in a real window while another thread plays notes, as a host does: catches crashes that only
 * happen with the editor open and sound running.   BrkStress [seconds] */
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <atomic>
#include <thread>

static bool visibleIn(juce::Component &k, juce::Component &top)
{
    for (auto *c = &k; c != nullptr && c != &top; c = c->getParentComponent())
        if (!c->isVisible()) return false;
    return true;
}

int main(int argc, char **argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    juce::SystemStats::setApplicationCrashHandler([](void *) {
        std::fprintf(stderr, "CRASH\n%s\n", juce::SystemStats::getStackBacktrace().toRawUTF8());
        std::_Exit(3);
    });
    const int secs = argc > 1 ? std::atoi(argv[1]) : 10;
    BrkProcessor proc;
    {   /* a held note while the programs are stepped through fast (1 > 2 > 3 > 4 ...): afterwards it still sounds */
        proc.setPlayConfigDetails(0, 2, 48000.0, 256);
        proc.prepareToPlay(48000.0, 256);
        juce::AudioBuffer<float> buf(2, 256);
        auto block = [&](juce::MidiBuffer m) { buf.clear(); proc.processBlock(buf, m); return buf.getMagnitude(0, 256); };
        juce::MidiBuffer on; on.addEvent(juce::MidiMessage::noteOn(1, 60, (juce::uint8)110), 0);
        block(on);
        const int np = juce::jmax(1, proc.getNumPrograms());
        float worst = 1.0f;
        for (int round = 0; round < 12; round++) {
            for (int p = 0; p < juce::jmin(np, 4); p++) {
                proc.setCurrentProgram(p);
                juce::MidiBuffer hit;   /* (notes smashed meanwhile: a chord on, the last one off) */
                for (int k : {48, 55, 63, 67}) hit.addEvent(juce::MidiMessage::noteOn(1, k + round % 3, (juce::uint8)120), 3);
                block(hit);
                juce::MidiBuffer let; for (int k : {48, 55, 63, 67}) let.addEvent(juce::MidiMessage::noteOff(1, k + round % 3), 0);
                block({});
                block(let);
                block({});
            }
            float pk = 0; for (int b = 0; b < 40; b++) pk = juce::jmax(pk, block({}));
            worst = juce::jmin(worst, pk);
        }
        juce::MidiBuffer off; off.addEvent(juce::MidiMessage::noteOff(1, 60), 0); block(off);
        for (int b = 0; b < 400; b++) block({});
        juce::MidiBuffer on2; on2.addEvent(juce::MidiMessage::noteOn(1, 64, (juce::uint8)110), 0);
        float fresh = block(on2); for (int b = 0; b < 40; b++) fresh = juce::jmax(fresh, block({}));
        std::printf("preset stepping: held note quietest %.4f, new note after %.4f\n", worst, fresh);
        if (worst < 0.003f || fresh < 0.003f) { std::puts("PRESET MUTE FAIL"); return 2; }
        juce::MidiBuffer off2; off2.addEvent(juce::MidiMessage::noteOff(1, 64), 0); block(off2);
    }
    {   /* gestures: a move of 40 changes is one gesture; it closes by itself 300 ms after the last change */
        struct Count : juce::AudioProcessorListener {
            int begins = 0, ends = 0;
            void audioProcessorParameterChanged(juce::AudioProcessor *, int, float) override {}
            void audioProcessorChanged(juce::AudioProcessor *, const ChangeDetails &) override {}
            void audioProcessorParameterChangeGestureBegin(juce::AudioProcessor *, int) override { begins++; }
            void audioProcessorParameterChangeGestureEnd(juce::AudioProcessor *, int) override { ends++; }
        } count;
        proc.addListener(&count);
        for (int i = 0; i < 40; i++) proc.setValue(f5::P_MPH_X, i);
        const int during = count.begins;
        juce::MessageManager::getInstance()->runDispatchLoopUntil(600);
        proc.removeListener(&count);
        std::printf("gestures: %d begin while moving, %d begin / %d end after\n", during, count.begins, count.ends);
        if (during != 1 || count.begins != count.ends) { std::puts("GESTURE FAIL"); return 2; }
    }
    proc.setPlayConfigDetails(0, 2, 48000.0, 256);
    proc.prepareToPlay(48000.0, 256);
    std::atomic<bool> run{true};
    std::thread audio([&] {
        juce::AudioBuffer<float> buf(2, 256);
        juce::Random r(7);
        long b = 0;
        while (run.load()) {
            juce::MidiBuffer m;
            if (b % 40 == 0)
                for (int k = 0; k < 4; k++) m.addEvent(juce::MidiMessage::noteOn(1, 36 + r.nextInt(48), (juce::uint8)100), k);
            if (b % 40 == 30)
                for (int n = 0; n < 128; n++) m.addEvent(juce::MidiMessage::noteOff(1, n), 0);
            if (b % 7 == 0) m.addEvent(juce::MidiMessage::controllerEvent(1, 1, r.nextInt(128)), 3);
            buf.clear();
            proc.processBlock(buf, m);
            b++;
            std::this_thread::sleep_for(std::chrono::microseconds(2000));
        }
    });
    {
        std::unique_ptr<juce::AudioProcessorEditor> ed(proc.createEditor());
        ed->setSize(BrkPanel::W, BrkPanel::H);
        {   /* the matrix pads (MODS): left click makes a route and picks it, left click on the picked one takes it
               out, a lit pad not picked is picked first, a right click takes a lit one out at once, a right click on a
               dark pad does nothing; a click near a pad's edge still hits it */
            BrkPanel *pn = nullptr;
            for (auto *k : ed->getChildren())
                if (auto *p = dynamic_cast<BrkPanel *>(k)) pn = p;
            juce::Component *grid = nullptr;
            for (auto *k : pn->getChildren())
                if (juce::String(typeid(*k).name()).contains("MatrixGrid")) grid = k;
            pn->gridMode = 1;
            auto routes = [&] { int n = 0; for (int i = 0; i < f5::NMAT; i++) n += proc.value(f5::P_MAT_S + i) != f5::MS_OFF && proc.value(f5::P_MAT_D + i) != f5::MD_OFF; return n; };
            auto src = juce::Desktop::getInstance().getMainMouseSource();
            auto click = [&](int r, int c, bool right, float dx = 0.0f) {
                auto at = juce::Point<float>(924 + (float)(r / 6) * (74 + 8 * 19 + 8) + 74 + 19 * ((float)c + 0.5f) + dx, 710 + 19 * ((float)(r % 6) + 0.5f)) - grid->getPosition().toFloat();
                auto mods = juce::ModifierKeys(right ? juce::ModifierKeys::rightButtonModifier : juce::ModifierKeys::leftButtonModifier);
                auto t = juce::Time::getCurrentTime();
                juce::MouseEvent ev(src, at, mods, 0.0f, 0, 0, 0, 0, grid, grid, t, at, t, 1, false);
                grid->mouseDown(ev);
                grid->mouseUp(ev);
            };
            bool ok = grid != nullptr;
            const int r0 = routes();
            click(2, 3, false);        ok = ok && routes() == r0 + 1;
            click(2, 3, false);        ok = ok && routes() == r0;
            click(2, 3, false, 8.0f);  ok = ok && routes() == r0 + 1;   /* (8 px off the middle: still that pad) */
            click(7, 5, false);        ok = ok && routes() == r0 + 2;
            click(2, 3, false);        ok = ok && routes() == r0 + 2;   /* (picked, not out) */
            click(7, 5, true);         ok = ok && routes() == r0 + 1;   /* (right click: out) */
            click(9, 1, true);         ok = ok && routes() == r0 + 1;   /* (right click on a dark pad: nothing) */
            {   /* rapid left clicks (each one a "double click" to the system): on, off, on, off - every click counts */
                auto at = juce::Point<float>(924 + 74 + 19 * 4.5f, 710 + 19 * 4.5f) - grid->getPosition().toFloat();
                auto mods = juce::ModifierKeys(juce::ModifierKeys::leftButtonModifier);
                const int r1 = routes();
                for (int k = 0; k < 4; k++) {
                    auto t = juce::Time::getCurrentTime();
                    juce::MouseEvent ev(src, at, mods, 0.0f, 0, 0, 0, 0, grid, grid, t, at, t, k + 1, false);
                    grid->mouseDown(ev);
                    grid->mouseUp(ev);
                    ok = ok && routes() == r1 + (k % 2 == 0 ? 1 : 0);
                }
            }
            std::printf("matrix pads: %s\n", ok ? "ok" : "FAIL");
            if (!ok) return 2;
        }
        if (std::getenv("AUDIT")) {   /* every key on the panel and in STUDIO: a left click must change something (a value, the view, a page,
                                         the picture); prints those that do nothing */
            auto left = juce::ModifierKeys(juce::ModifierKeys::leftButtonModifier);
            auto src = juce::Desktop::getInstance().getMainMouseSource();
            BrkPanel *pn = nullptr;
            for (auto *k : ed->getChildren()) if (auto *p = dynamic_cast<BrkPanel *>(k)) pn = p;
            auto snap = [&] {
                juce::String s;
                for (int i = 0; i < f5::NPARAM; i++) s << proc.value(i) << ",";
                s << pn->gridMode << pn->matPage << pn->presetBank << proc.uiView << proc.getCurrentProgram();
                juce::Image im(juce::Image::RGB, ed->getWidth() / 2, ed->getHeight() / 2, true, juce::SoftwareImageType());
                { juce::Graphics g(im); g.addTransform(juce::AffineTransform::scale(0.5f)); ed->paintEntireComponent(g, true); }
                juce::uint64 h = 0;
                for (int y = 0; y < im.getHeight(); y += 2) for (int x = 0; x < im.getWidth(); x += 2) h = h * 31u + (juce::uint64)im.getPixelAt(x, y).getARGB();
                return std::make_pair(s, h);
            };
            for (int view = 0; view < 2; view++) {
                std::vector<juce::Component::SafePointer<juce::Component>> all;
                std::function<void(juce::Component &)> gather = [&](juce::Component &c) { for (auto *k : c.getChildren()) { all.push_back(k); gather(*k); } };
                gather(*ed);
                int n = 0;
                for (auto &sp : all) {
                    auto *k = sp.getComponent();
                    if (k == nullptr || !visibleIn(*k, *ed)) continue;
                    const juce::String nm = typeid(*k).name();
                    if (nm.contains("Knob") || nm.contains("Fader") || nm.contains("Wheel") || nm.contains("Ribbon") || nm.contains("Morphee") || nm.contains("Grid") || nm.contains("Seg") || nm.contains("Tooltip") || nm.contains("Tab") || nm.contains("Shade")) continue;
                    auto before = snap();
                    auto mid = k->getLocalBounds().getCentre().toFloat();
                    auto t = juce::Time::getCurrentTime();
                    juce::MouseEvent ev(src, mid, left, 0.0f, 0, 0, 0, 0, k, k, t, mid, t, 1, false);
                    k->mouseDown(ev);
                    if (sp == nullptr) continue;
                    k->mouseUp(ev);
                    juce::MessageManager::getInstance()->runDispatchLoopUntil(60);
                    n++;
                    if (snap() == before)
                        std::printf("NOTHING view %d %s at %d,%d '%s'\n", view, nm.toRawUTF8(), k->getBounds().getCentreX(), k->getBounds().getCentreY(), k->getName().toRawUTF8());
                }
                std::printf("view %d: %d clicked\n", view, n);
                for (auto *c : ed->getChildren()) if (juce::String(typeid(*c).name()).contains("StudioView")) { for (auto *o : ed->getChildren()) o->setVisible(false); c->setVisible(true); }
            }
            std::puts("audit done");
            std::fflush(stdout);
            std::_Exit(0);   /* (a check only: no orderly teardown needed) */
        }
        if (std::getenv("DRAG")) {   /* every control of the panel and of STUDIO dragged to its ends, wheeled and double-clicked, the
                                        tooltip asked, while it plays with DELAY and REVERB up (a report: raised both, it crashed) */
            auto src = juce::Desktop::getInstance().getMainMouseSource();
            auto left = juce::ModifierKeys(juce::ModifierKeys::leftButtonModifier);
            for (int round = 0; round < 3; round++)
                for (int view = 0; view < 2; view++) {
                    for (auto *c : ed->getChildren()) {
                        const bool st = juce::String(typeid(*c).name()).contains("StudioView");
                        c->setVisible(st == (view == 1));
                    }
                    std::vector<juce::Component::SafePointer<juce::Component>> all;
                    std::function<void(juce::Component &)> gather = [&](juce::Component &c) { for (auto *k : c.getChildren()) { all.push_back(k); gather(*k); } };
                    gather(*ed);
                    int n = 0;
                    for (auto &sp : all) {
                        auto *k = sp.getComponent();
                        if (k == nullptr || !visibleIn(*k, *ed)) continue;
                        const juce::String nm = typeid(*k).name();
                        if (!(nm.contains("Knob") || nm.contains("Fader") || nm.contains("Wheel") || nm.contains("Ribbon") || nm.contains("Morphee") || nm.contains("Slider") || nm.contains("Oled"))) continue;
                        proc.setValue(f5::P_DLY_TYPE, (n + round) % 3);
                        proc.setValue(f5::P_REV_TYPE, (n / 3 + round) % 3);
                        auto mid = k->getLocalBounds().getCentre().toFloat();
                        auto t = juce::Time::getCurrentTime();
                        auto at = [&](float dx, float dy, int clicks) { return juce::MouseEvent(src, mid + juce::Point<float>(dx, dy), left, 0.0f, 0, 0, 0, 0, k, k, t, mid, t, clicks, true); };
                        if (auto *tc = dynamic_cast<juce::TooltipClient *>(k)) tc->getTooltip();
                        k->mouseEnter(at(0, 0, 0));
                        k->mouseMove(at(1, 1, 0));
                        k->mouseDown(at(0, 0, 1));
                        for (int d : {-20, -120, -400, 100, 400, -300}) {
                            if (sp == nullptr) break;
                            k->mouseDrag(at((float)d * 0.3f, (float)d, 1));
                            juce::MessageManager::getInstance()->runDispatchLoopUntil(4);
                            juce::Image im(juce::Image::RGB, ed->getWidth() / 3, ed->getHeight() / 3, true, juce::SoftwareImageType());
                            juce::Graphics g(im);
                            g.addTransform(juce::AffineTransform::scale(1.0f / 3.0f));
                            if (d == 400) ed->paintEntireComponent(g, true);
                        }
                        if (sp == nullptr) continue;
                        k->mouseUp(at(0, 0, 1));
                        juce::MouseWheelDetails w{0.0f, 0.5f, false, false, false};
                        for (int q = 0; q < 5; q++) k->mouseWheelMove(at(0, 0, 0), w);
                        k->mouseDoubleClick(at(0, 0, 2));
                        k->mouseExit(at(0, 0, 0));
                        proc.setValue(f5::P_DLY_MIX, 127);
                        proc.setValue(f5::P_REV_MIX, 127);
                        n++;
                    }
                    std::printf("round %d view %d: %d controls dragged\n", round, view, n);
                    std::fflush(stdout);
                }
        }
        if (std::getenv("REALWIN")) {   /* (a real window, painted by the system: on a Mac, CoreGraphics) */
            ed->addToDesktop(juce::ComponentPeer::windowHasTitleBar);
            ed->setVisible(true);
            juce::MessageManager::getInstance()->runDispatchLoopUntil(secs * 1000);
            std::puts("window ran");
        }
        /* (no window: the timers run in the loop, the whole editor is painted 30 times a second as a host would) */
        const auto end = juce::Time::getMillisecondCounter() + (juce::uint32)secs * 1000;
        int frames = 0;
        while (juce::Time::getMillisecondCounter() < end) {
            juce::MessageManager::getInstance()->runDispatchLoopUntil(33);
            /* (a Retina screen: twice the pixels; the window resized now and then) */
            if (frames % 20 == 10)
                ed->setSize((int)(BrkPanel::W * (0.5 + 0.05 * (frames % 9))), (int)(BrkPanel::H * (0.5 + 0.05 * (frames % 9))));
            const float sc = std::getenv("SCALE") ? (float)std::atof(std::getenv("SCALE")) : 2.0f;
            juce::Image im(juce::Image::ARGB, (int)(ed->getWidth() * sc), (int)(ed->getHeight() * sc), true, juce::SoftwareImageType());
            juce::Graphics g(im);
            g.addTransform(juce::AffineTransform::scale(sc));
            ed->paintEntireComponent(g, true);
            frames++;
        }
        std::printf("frames %d\n", frames);
        /* the program changed while it plays (a user stepping through presets) */
        for (int i = 0; i < proc.getNumPrograms() * 2; i++) {
            proc.setCurrentProgram(i % proc.getNumPrograms());
            juce::MessageManager::getInstance()->runDispatchLoopUntil(100);
            juce::Image im(juce::Image::ARGB, BrkPanel::W, BrkPanel::H, true, juce::SoftwareImageType());
            juce::Graphics g(im);
            ed->paintEntireComponent(g, true);
        }
    }
    run = false;
    audio.join();
    std::puts("stress ok");
}
