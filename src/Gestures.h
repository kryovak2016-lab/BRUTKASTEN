/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (BRUTKASTEN) */
/* One automation gesture per move, not per mouse event: touch() opens a parameter's gesture (if it is not open yet),
 * hold() keeps it open while the mouse is down, and a gesture nobody holds is closed 300 ms after its last change.
 * So a drag, a wheel turn or the Morphee's Z ramp reach the host as one touch (touch automation keeps the new values).
 * Message thread only. */
#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <map>

namespace gest
{
class Gestures : private juce::Timer
{
public:
    ~Gestures() override { closeAll(); }
    void touch(juce::RangedAudioParameter *p)
    {
        if (p == nullptr) return;
        auto &g = open[p];
        if (!g.on) { p->beginChangeGesture(); g.on = true; }
        g.last = juce::Time::getMillisecondCounter();
        if (!isTimerRunning()) startTimer(50);
    }
    void hold(juce::RangedAudioParameter *p, bool on)
    {
        if (p == nullptr) return;
        if (on) touch(p);
        auto it = open.find(p);
        if (it == open.end()) return;
        it->second.held += on ? 1 : -1;
        if (it->second.held < 0) it->second.held = 0;
        it->second.last = juce::Time::getMillisecondCounter();
    }
    void closeAll()
    {
        stopTimer();
        for (auto &[p, g] : open)
            if (g.on) p->endChangeGesture();
        open.clear();
    }
    bool isOpen(juce::RangedAudioParameter *p) const { auto it = open.find(p); return it != open.end() && it->second.on; }

private:
    struct G { bool on = false; int held = 0; juce::uint32 last = 0; };
    std::map<juce::RangedAudioParameter *, G> open;
    void timerCallback() override
    {
        const auto now = juce::Time::getMillisecondCounter();
        for (auto it = open.begin(); it != open.end();)
            if (it->second.held == 0 && now - it->second.last > 300) {
                if (it->second.on) it->first->endChangeGesture();
                it = open.erase(it);
            } else
                ++it;
        if (open.empty()) stopTimer();
    }
};

/* a wheel turn in steps: a notched mouse one step a notch (as before); a trackpad or Magic Mouse sends many small
 * smooth deltas - they are summed up, about ten steps for a full swipe, instead of a step each */
inline int wheelSteps(float &acc, const juce::MouseWheelDetails &w)
{
    if (!w.isSmooth) { acc = 0.0f; return w.deltaY > 0 ? 1 : w.deltaY < 0 ? -1 : 0; }
    acc += w.deltaY * 12.0f;
    const int n = (int)acc;
    acc -= (float)n;
    return n;
}
} // namespace gest
