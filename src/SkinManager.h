#pragma once
#include <array>
#include <string_view>
#include <juce_gui_basics/juce_gui_basics.h>

namespace BrutkastenSkins {

struct SkinEntry {
    std::string_view displayName;
    std::string_view resourceFile;
};

// Keeps your 3 existing skins + adds all 8 new custom skins (11 total)
inline constexpr std::array<SkinEntry, 11> kAllSkins {{
    // Existing 3 skins
    {"DEFAULT",              "skin_default.jpeg"},
    {"STUDIO DARK",          "skin_studio_dark.jpeg"},
    {"RAINBOW CYBER",        "skin_brutk_rainbow_panel.jpeg"},
    // New 8 skins
    {"PLATINUM PSYCHE",      "skin_brutk_platinum_panel.jpeg"},
    {"PLATINUM BLUE PINK",   "skin_brutk_platinum_blue_pink.jpeg"},
    {"WHITE & PINKY",        "skin_brutk_white_pink.jpeg"},
    {"CUSTOM PIMPING",       "skin_brutk_custom_pimping.jpeg"},
    {"CYBER BLACK GREEN",    "skin_brutk_cyber_black_green.jpeg"},
    {"CUSTOM HEAT",          "skin_brutk_custom_heat.jpeg"},
    {"SUNRISE ORANGE PINK",  "skin_brutk_sunrise_orange_pink.png"},
    {"MIDAS GOLD TOUCH",     "skin_brutk_midas_gold.jpeg"},
}};

class SkinSwitcher {
public:
    SkinSwitcher() = default;

    int getCurrentIndex() const noexcept { return currentIndex; }
    const SkinEntry& getCurrentSkin() const noexcept { return kAllSkins[static_cast<size_t>(currentIndex)]; }

    // Call this from the SKIN button onClick
    const SkinEntry& cycleNext() noexcept {
        currentIndex = (currentIndex + 1) % static_cast<int>(kAllSkins.size());
        return getCurrentSkin();
    }

    // Helper to place the SKIN button right beside the PHONE button
    static juce::Rectangle<int> boundsBesidePhoneButton(const juce::Rectangle<int>& phoneBounds, int gapPx = 8) {
        return { phoneBounds.getRight() + gapPx, phoneBounds.getY(), phoneBounds.getWidth(), phoneBounds.getHeight() };
    }

private:
    int currentIndex = 0;
};

} // namespace BrutkastenSkins
