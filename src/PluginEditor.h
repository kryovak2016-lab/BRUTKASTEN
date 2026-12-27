/* the looks: the rendered original, four painted ones (tools/design/skins.py) and the three BRUTKASTEN ones.
   winds empty: the classic case pictures (winds0/1/2) are kept under the new panel. */
struct Skin { const char *name, *file, *winds; };
inline constexpr Skin SKINS[] = {
    { "CLASSIC", "", "" },
    { "OIL SLICK", "oil", "oil" },
    { "CANDY", "candy", "candy" },
    { "CRYSTAL ZEBRA", "crystal", "crystal" },
    { "BONE & LACQUER", "bone", "bone" },
    { "BRUTKASTEN RED", "brutk_red", "" },
    { "BRUTKASTEN GREEN", "brutk_green", "" },
    { "BRUTKASTEN RAINBOW", "brutk_rainbow", "" }
};
class SkinButton : public juce::Button
{
public:
    SkinButton() : juce::Button("SKINS") { setMouseCursor(juce::MouseCursor::PointingHandCursor); }
    void paintButton(juce::Graphics &, bool over, bool down) override;
    juce::String label;
/* the looks: the rendered original and four painted ones (tools/design/skins.py) */
struct Skin { const char *name, *file; };
inline constexpr Skin SKINS[] = { { "CLASSIC", "" }, { "OIL SLICK", "oil" }, { "CANDY", "candy" }, { "CRYSTAL ZEBRA", "crystal" }, { "BONE & LACQUER", "bone" } };
class SkinButton : public juce::Button
{
public:
    SkinButton() : juce::Button("SKIN") { setMouseCursor(juce::MouseCursor::PointingHandCursor); }
    void paintButton(juce::Graphics &, bool over, bool down) override;
};
