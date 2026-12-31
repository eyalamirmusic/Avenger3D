#include "Film/Performance/Tablet.h"

// What the footage shows of the tablet being played, one passage for each of its
// setups. Times are the film's, points are on the screen.
namespace Avenger::Performance
{
namespace
{
using namespace Characters;
using namespace Props;

using Seen = std::vector<TabletTouchSeen>;

constexpr auto left = Side::Left;
constexpr auto right = Side::Right;

TabletMoment lifted(double from, double to, Side hand, double ease = 0.24)
{
    return {from, to, hand, TabletRole::Lifted, ease};
}

TabletPlaying startScreen()
{
    auto start = ipadButtonBox(IPadButton::Start).centre();
    auto below = [&](float across, float down) { return Vec2 {start.x + across, start.y + down}; };

    // On the marker under the waveform's end, which it takes along.
    auto marker = [](float share)
    { return Vec2 {ipadWaveBox.x + share * ipadWaveBox.width, ipadWaveBox.y + ipadWaveBox.height + 32.f}; };

    auto how = TabletPlaying {.screen = IPadScreen::Start, .style = TabletStyle::Pointing};
    how.left = {.role = TabletRole::Away, .angle = 31.f, .away = Vec3 {-0.15f, 0.05f, 0.21f}};
    how.right = {.role = TabletRole::Away, .away = Vec3 {0.22f, 0.03f, 0.3f}};
    how.touches = {
        // Read frame by frame, with the way in and out: from under the picture at
        // 3.72, on the button from about 4.2 to 5.28, and gone again by 5.76.
        {.start = 3.68,
         .end = 5.8,
         .at = below(-160.f, 740.f),
         .slide = {{3.76, below(-140.f, 550.f)},
                   {3.84, below(-105.f, 360.f)},
                   {3.92, below(-85.f, 240.f)},
                   {4.0, below(-55.f, 110.f)},
                   {4.08, below(-28.f, 56.f)},
                   {4.21, below(0.f, 30.f)},
                   {4.9, below(2.f, 14.f)},
                   {5.24, below(6.f, 4.f)},
                   {5.32, below(-6.f, 60.f)},
                   {5.4, below(-38.f, 150.f)},
                   {5.48, below(-68.f, 275.f)},
                   {5.56, below(-95.f, 430.f)},
                   {5.64, below(-140.f, 545.f)},
                   {5.72, below(-190.f, 680.f)},
                   {5.8, below(-225.f, 900.f)}}},
        {.start = 7.3, .end = 8.2, .at = below(0.f, 32.f), .slide = {{7.8, below(0.f, 22.f)}, {8.1, below(6.f, 3.f)}}},
        {.start = 8.9,
         .end = 11.2,
         .at = marker(1.f),
         .slide = {{9.4, marker(1.f)}, {9.8, marker(0.91f)}, {10.2, marker(0.72f)}, {10.6, marker(0.47f)}, {11.0, marker(0.29f)}}}};

    for (auto& touch: how.touches)
    {
        touch.hand = left;
        touch.finger = Finger::Index;
    }

    how.fillsIn = false;
    how.body = 0.f;
    return how;
}

TabletPlaying touchKeys()
{
    constexpr auto cSharp = Vec2 {251.f, 480.f};
    constexpr auto dSharp = Vec2 {396.f, 500.f};
    constexpr auto fSharp = Vec2 {634.f, 500.f};
    constexpr auto gSharp = Vec2 {768.f, 470.f};
    constexpr auto aSharp = Vec2 {902.f, 500.f};
    constexpr auto lowB = Vec2 {60.f, 640.f};
    constexpr auto d = Vec2 {325.f, 620.f};
    constexpr auto e = Vec2 {450.f, 640.f};
    constexpr auto a = Vec2 {860.f, 590.f};

    constexpr auto thumb = Finger::Thumb;
    constexpr auto index = Finger::Index;
    constexpr auto middle = Finger::Middle;
    constexpr auto ring = Finger::Ring;
    constexpr auto little = Finger::Little;

    auto how = TabletPlaying {.screen = IPadScreen::KeysBlue, .style = TabletStyle::Chords};
    how.left.angle = 4.f;
    how.right.angle = -12.f;
    how.touches = Seen {
        // Shot 023.
        {29.9, 30.75, cSharp, left, middle}, {29.9, 31.85, fSharp, right, index},
        {29.9, 30.95, d, left, index}, {29.9, 30.75, a, right, ring},
        {31.05, 31.85, cSharp, left, middle}, {31.05, 31.85, dSharp, left, index},
        {31.05, 31.85, aSharp, right, ring},
        {32.2, 32.6, dSharp, left, index}, {32.2, 32.6, gSharp, right, middle}, {32.2, 32.6, e, left, thumb},

        // Shot 028.
        {37.3, 37.6, dSharp, left, index}, {37.3, 38.4, fSharp, right, index}, {37.3, 37.6, aSharp, right, ring},
        {37.65, 38.4, cSharp, left, middle}, {37.65, 38.4, d, left, index}, {37.65, 38.4, a, right, ring},

        // Shot 031.
        {39.4, 39.72, cSharp, left, middle}, {39.4, 39.72, dSharp, left, index},
        {39.4, 39.72, fSharp, right, index}, {39.4, 39.72, aSharp, right, ring},
        {39.8, 40.2, dSharp, left, index}, {39.8, 40.2, gSharp, right, middle}, {39.8, 40.2, e, left, thumb},

        // Shot 053.
        {65.9, 67.1, dSharp, left, index}, {65.9, 68.3, fSharp, right, index},
        {65.9, 67.1, aSharp, right, ring}, {65.9, 67.1, lowB, left, little},
        {67.2, 67.95, cSharp, left, middle}, {67.2, 68.1, d, left, index}, {67.2, 67.95, a, right, ring},
        {68.4, 69.3, cSharp, left, middle}, {68.4, 69.3, dSharp, left, index},
        {68.4, 69.3, fSharp, right, index}, {68.4, 69.3, aSharp, right, ring}};
    how.fillsIn = false;
    how.body = 0.f;
    return how;
}

TabletPlaying closeUp()
{
    auto how = TabletPlaying {.screen = IPadScreen::LeadBlue};
    how.left.role = TabletRole::Holds;
    how.right = {.fromX = 200.f, .toX = 960.f, .angle = -22.f};

    // Every fifth of a second, until the last: down the keys in one sweep.
    how.touches = Seen {
        {141.5, 142.1, {224.f, 500.f}},  {142.1, 142.3, {304.f, 480.f}}, {142.3, 143.1, {224.f, 510.f}},
        {143.1, 143.3, {301.f, 480.f}},  {143.3, 143.5, {224.f, 480.f}}, {143.5, 143.7, {304.f, 480.f}},
        {143.7, 144.3, {384.f, 510.f}},  {144.3, 144.5, {426.f, 470.f}}, {144.5, 144.7, {656.f, 480.f}},
        {144.7, 145.1, {912.f, 480.f}},  {145.1, 145.3, {656.f, 400.f}}, {145.3, 145.5, {272.f, 490.f}},
        {145.5, 145.7, {224.f, 490.f}},  {145.7, 145.9, {304.f, 480.f}}, {145.9, 146.1, {656.f, 500.f}},
        {146.1, 146.5, {426.f, 490.f}},  {146.1, 146.5, {710.f, 490.f}}, {146.5, 146.9, {784.f, 500.f}},
        {146.9, 147.1, {304.f, 480.f}},  {147.1, 147.3, {912.f, 520.f}},
        {.start = 147.3,
         .end = 148.3,
         .at = {992.f, 490.f},
         .finger = Finger::Index,
         .slide = {{147.64, {992.f, 480.f}}, {147.8, {896.f, 400.f}}, {147.92, {780.f, 380.f}},
                   {148.04, {640.f, 370.f}}, {148.12, {304.f, 470.f}}, {148.2, {224.f, 490.f}},
                   {148.28, {64.f, 560.f}}}}};

    for (auto& touch: how.touches)
        touch.hand = right;

    how.moments = {{148.3, 200.0, right, TabletRole::Away, 0.3}};
    how.right.away = Vec3 {-0.12f, 0.06f, 0.24f};
    how.from = 139.0;
    how.to = 149.4;
    return how;
}

TabletPlaying endCard()
{
    auto how = TabletPlaying {.screen = IPadScreen::LeadBlue};
    how.left = {.fromX = 90.f, .toX = 420.f, .angle = 12.f};
    how.right = {.fromX = 480.f, .toX = 960.f, .angle = -24.f};

    // The keys are clipped to white: read from the hands, in the two stretches
    // where both can be followed.
    constexpr auto index = Finger::Index;
    constexpr auto middle = Finger::Middle;
    how.touches = Seen {
        {183.0, 183.24, {713.f, 648.f}, right, index},
        {183.0, 183.3, {290.f, 500.f}, left, index},
        {183.32, 184.18, {604.f, 540.f}, right, index,
         {{183.64, {590.f, 459.f}}, {183.8, {583.f, 398.f}}, {184.12, {581.f, 334.f}}}},
        {184.2, 185.5, {270.f, 350.f}, left, index},
        {184.2, 185.5, {150.f, 400.f}, left, middle},
        {184.27, 184.38, {650.f, 320.f}, right, index},
        {184.45, 185.7, {903.f, 480.f}, right, index,
         {{184.6, {979.f, 638.f}}, {184.76, {880.f, 690.f}}, {184.92, {915.f, 658.f}}, {185.08, {948.f, 537.f}},
          {185.24, {973.f, 449.f}}, {185.4, {952.f, 428.f}}, {185.56, {928.f, 413.f}}, {185.7, {813.f, 349.f}}}},

        // Up to the buttons.
        {185.9, 186.12, {486.f, 171.f}, right, index, {{186.08, {430.f, 140.f}}}},

        {190.7, 191.45, {290.f, 350.f}, left, index},
        {191.32, 192.0, {618.f, 533.f}, right, index,
         {{191.48, {616.f, 470.f}}, {191.64, {610.f, 436.f}}, {191.8, {557.f, 414.f}}, {191.96, {500.f, 394.f}}}},
        {192.0, 192.62, {495.f, 390.f}, right, index,
         {{192.12, {490.f, 375.f}}, {192.28, {360.f, 401.f}}, {192.44, {331.f, 415.f}}, {192.6, {325.f, 426.f}}}},
        {192.72, 192.84, {576.f, 451.f}, right, index},
        {192.92, 193.64, {745.f, 408.f}, right, middle,
         {{193.08, {734.f, 330.f}}, {193.4, {704.f, 312.f}}, {193.56, {645.f, 310.f}}}},
        {193.72, 193.8, {557.f, 332.f}, right, index},
        {193.88, 194.2, {390.f, 530.f}, right, index, {{194.04, {314.f, 614.f}}}}};

    how.moments = {{177.0, 181.2, left, TabletRole::Rests, 0.4},
                   {188.6, 189.2, left, TabletRole::Rests, 0.4},
                   lifted(190.95, 191.2, right, 0.2),
                   {191.62, 194.9, left, TabletRole::Rests, 0.3},
                   lifted(194.9, 195.25, right, 0.24),
                   lifted(194.9, 200.0, left, 0.24)};
    how.from = 172.0;
    how.to = 196.4;
    how.busy = 1.f;
    how.slides = 0.6f;
    return how;
}

TabletPlaying lapFront()
{
    auto how = TabletPlaying {.screen = IPadScreen::LeadBlue};
    how.moments = {lifted(11.35, 11.9, left),
                   lifted(12.5, 12.95, right),
                   lifted(14.08, 14.56, left, 0.16),
                   lifted(14.05, 14.6, right, 0.16),
                   lifted(15.25, 16.2, left),
                   lifted(15.3, 16.2, right)};
    how.from = 10.8;
    how.to = 16.0;
    how.busy = 0.95f;
    how.slides = 0.15f;
    how.body = 1.4f;
    return how;
}

TabletPlaying lapSide()
{
    auto how = TabletPlaying {.screen = IPadScreen::LeadBlue};
    how.left.role = TabletRole::Holds;
    how.right = {.fromX = 220.f, .toX = 900.f, .angle = -20.f};
    how.from = 135.5;
    how.to = 140.6;
    how.busy = 0.95f;
    how.slides = 0.5f;
    return how;
}

TabletPlaying synth()
{
    auto how = TabletPlaying {.screen = IPadScreen::LeadViolet};
    how.left.role = TabletRole::Rests;
    how.right = {.fromX = 260.f, .toX = 900.f, .angle = -18.f, .away = Vec3 {0.05f, 0.12f, 0.3f}};
    how.moments = {{96.85, 100.0, right, TabletRole::Away, 0.35}};
    how.from = 93.5;
    how.to = 97.0;
    how.busy = 0.9f;
    how.slides = 0.5f;
    return how;
}

TabletPlaying desk()
{
    auto how = TabletPlaying {.screen = IPadScreen::LeadViolet};
    how.left.away = Vec3 {-0.06f, 0.1f, 0.25f};
    how.right.away = Vec3 {0.06f, 0.1f, 0.25f};
    how.moments = {{101.42, 104.0, left, TabletRole::Away, 0.3}, {101.4, 104.0, right, TabletRole::Away, 0.3}};
    how.from = 98.9;
    how.to = 101.5;
    how.busy = 1.f;
    how.slides = 0.15f;
    how.body = 0.5f;
    return how;
}

TabletPlaying deskLap()
{
    auto how = TabletPlaying {.screen = IPadScreen::LeadBlue};
    how.right.fromX = 480.f;
    how.moments = {{151.4, 160.0, left, TabletRole::Holds, 0.35}};
    how.touches = Seen {touchOnKey(152.0, 152.22, how.screen, 61, left, Finger::Index),
                        touchOnKey(152.9, 153.12, how.screen, 63, left, Finger::Index)};
    how.from = 149.0;
    how.to = 154.0;
    how.busy = 0.9f;
    return how;
}

TabletPlaying onFloor()
{
    auto how = TabletPlaying {.screen = IPadScreen::LeadBlue};
    how.moments = {lifted(153.0, 154.3, left, 0.4),
                   lifted(153.0, 154.2, right, 0.4),
                   lifted(156.2, 160.0, left, 0.5)};
    how.from = 153.0;
    how.to = 159.4;
    how.busy = 0.75f;
    return how;
}
} // namespace

const TabletPlaying& tabletPassage(TabletPassage passage)
{
    // In the order of the enum.
    static const auto passages = std::vector<TabletPlaying> {
        startScreen(), touchKeys(), lapFront(), lapSide(), closeUp(), synth(), desk(), deskLap(), onFloor(), endCard()};
    return passages[static_cast<std::size_t>(passage)];
}
} // namespace Avenger::Performance
