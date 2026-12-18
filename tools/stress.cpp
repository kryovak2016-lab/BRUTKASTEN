/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (BRUTKASTEN) */
/* The editor open in a real window while another thread plays notes, as a host does: catches crashes that only
 * happen with the editor open and sound running.   BrkStress [seconds] */
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <atomic>
#include <thread>

int main(int argc, char **argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    juce::SystemStats::setApplicationCrashHandler([](void *) {
        std::fprintf(stderr, "CRASH\n%s\n", juce::SystemStats::getStackBacktrace().toRawUTF8());
        std::_Exit(3);
    });
    const int secs = argc > 1 ? std::atoi(argv[1]) : 10;
    BrkProcessor proc;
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
