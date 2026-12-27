/* the looks: the rendered original and four painted ones (tools/design/skins.py) */
struct Skin { const char *name, *file; };
inline constexpr Skin SKINS[] = { { "CLASSIC", "" }, { "OIL SLICK", "oil" }, { "CANDY", "candy" }, { "CRYSTAL ZEBRA", "crystal" }, { "BONE & LACQUER", "bone" } };
class SkinButton : public juce::Button
{
public:
    SkinButton() : juce::Button("SKIN") { setMouseCursor(juce::MouseCursor::PointingHandCursor); }
    void paintButton(juce::Graphics &, bool over, bool down) override;
};
