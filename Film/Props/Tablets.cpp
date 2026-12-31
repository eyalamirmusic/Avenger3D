#include "Film/Props/Tablets.h"

#include "Film/Kit/Canvas/CanvasSurface.h"
#include "Film/Kit/Materials/Materials.h"
#include "Film/Kit/Shapes/Shapes.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <numbers>
#include <utility>
#include <vector>

namespace Avenger::Props
{
namespace
{
constexpr auto pi = std::numbers::pi_v<float>;

// A point of a brush stroke, and how wide the stroke is there.
struct Dab
{
    float x = 0.f;
    float y = 0.f;
    float width = 0.f;
};

using Spine = std::vector<Dab>;

// Numbers from 0 to 1, the same ones every time.
class Dice
{
public:
    explicit Dice(std::uint32_t seed)
        : state(seed * 2654435761u + 12345u)
    {
    }

    float next()
    {
        state ^= state << 13u;
        state ^= state >> 17u;
        state ^= state << 5u;
        return static_cast<float>(state % 100000u) / 100000.f;
    }

    float between(float low, float high) { return low + (high - low) * next(); }

private:
    std::uint32_t state;
};

struct Tones
{
    Rgba dark, middle, light;
};

Spine smoothSpine(const Spine& dabs)
{
    constexpr auto samples = 10;
    auto smooth = Spine {};
    auto count = static_cast<int>(dabs.size());

    auto dabAt = [&](int i)
    { return dabs[static_cast<std::size_t>(std::clamp(i, 0, count - 1))]; };

    for (int i = 0; i < count - 1; ++i)
        for (int s = 0; s <= (i == count - 2 ? samples : samples - 1); ++s)
        {
            auto t = static_cast<float>(s) / static_cast<float>(samples);
            auto [a, b, c, d] =
                std::array<Dab, 4> {dabAt(i - 1), dabAt(i), dabAt(i + 1), dabAt(i + 2)};

            auto through = [t](float p, float q, float r, float w)
            {
                return 0.5f
                       * (2.f * q + (r - p) * t + (2.f * p - 5.f * q + 4.f * r - w) * t * t
                          + (3.f * q - p - 3.f * r + w) * t * t * t);
            };

            smooth.push_back({through(a.x, b.x, c.x, d.x),
                              through(a.y, b.y, c.y, d.y),
                              std::max(0.2f, through(a.width, b.width, c.width, d.width))});
        }

    return smooth;
}

// The outline of a stroke, `share` as wide, moved sideways.
Points strokeOutline(const Spine& spine, float share, Vec2 shift)
{
    auto left = Points {};
    auto right = Points {};

    for (std::size_t i = 0; i < spine.size(); ++i)
    {
        const auto& before = spine[i == 0 ? 0 : i - 1];
        const auto& after = spine[std::min(i + 1, spine.size() - 1)];
        auto x = after.x - before.x;
        auto y = after.y - before.y;
        auto size = std::max(std::hypot(x, y), 1e-4f);
        auto half = 0.5f * spine[i].width * share / size;
        auto across = Vec2 {-y * half, x * half};
        auto middle = Vec2 {spine[i].x + shift.x * spine[i].width,
                            spine[i].y + shift.y * spine[i].width};
        left.push_back(middle + across);
        right.push_back(middle - across);
    }

    // Half circles around both ends, from one side over to the other.
    auto addEnd = [&left](Vec2 from, Vec2 to)
    {
        auto middle = (from + to) * 0.5f;
        auto arm = from - middle;

        for (int i = 1; i < 6; ++i)
        {
            auto angle = -pi * static_cast<float>(i) / 6.f;
            auto [sine, cosine] = std::pair {std::sin(angle), std::cos(angle)};
            left.push_back(middle
                           + Vec2 {arm.x * cosine - arm.y * sine,
                                   arm.x * sine + arm.y * cosine});
        }
    };

    auto start = left.front();
    addEnd(left.back(), right.back());
    left.insert(left.end(), right.rbegin(), right.rend());
    addEnd(right.front(), start);
    return left;
}

// A picture under the brush.
struct Easel
{
    // A flat stroke of changing width.
    void brush(const Spine& dabs, const Paint& paint)
    {
        canvas.fillPolygon(strokeOutline(smoothSpine(dabs), 1.f, {}), paint);
    }

    // A rounded one, lit from `light`: arms, legs, hair, blades, folds.
    void round(const Spine& dabs, const Tones& tones)
    {
        constexpr auto layers = 12;
        auto spine = smoothSpine(dabs);

        for (int i = 0; i < layers; ++i)
        {
            auto share = static_cast<float>(i) / static_cast<float>(layers - 1);
            auto colour = share < 0.5f ? mix(tones.dark, tones.middle, 2.f * share)
                                       : mix(tones.middle, tones.light, 2.f * share - 1.f);
            canvas.fillPolygon(strokeOutline(spine, 1.f - 0.8f * share, light * (0.3f * share)),
                               colour.withAlpha(i == 0 ? 1.f : 0.5f));
        }
    }

    // A rounded lump inside a smooth outline.
    void lump(const Points& outline, const Tones& tones, float reach = 0.16f)
    {
        constexpr auto layers = 14;
        auto low = outline.front();
        auto high = low;

        for (auto point: outline)
        {
            low = {std::min(low.x, point.x), std::min(low.y, point.y)};
            high = {std::max(high.x, point.x), std::max(high.y, point.y)};
        }

        auto middle = (low + high) * 0.5f;
        auto size = std::min(high.x - low.x, high.y - low.y);

        for (int i = 0; i < layers; ++i)
        {
            auto share = static_cast<float>(i) / static_cast<float>(layers - 1);
            auto colour = share < 0.5f ? mix(tones.dark, tones.middle, 2.f * share)
                                       : mix(tones.middle, tones.light, 2.f * share - 1.f);
            auto moved = Points {};

            for (auto point: outline)
                moved.push_back(middle + (point - middle) * (1.f - 0.72f * share)
                                + light * (reach * size * share));

            canvas.fillCurve(moved, colour.withAlpha(i == 0 ? 1.f : 0.36f));
        }
    }

    void glow(Vec2 centre, float radius, const Rgba& colour, float strength)
    {
        canvas.fillCircle(centre,
                          radius,
                          Paint::radial(centre,
                                        radius,
                                        {{0.f, colour.withAlpha(strength)},
                                         {0.4f, colour.withAlpha(0.45f * strength)},
                                         {1.f, colour.withAlpha(0.f)}}));
    }

    // Billows scattered over a box: smoke, cloud, leaves.
    void billows(const Box2& box,
                 int count,
                 Vec2 radii,
                 const Rgba& from,
                 const Rgba& to,
                 float strength,
                 std::uint32_t seed)
    {
        auto dice = Dice {seed};

        for (int i = 0; i < count; ++i)
        {
            auto centre = Vec2 {box.x + box.width * dice.next(),
                                box.y + box.height * dice.next()};
            auto radius = dice.between(radii.x, radii.y);
            auto colour = mix(from, to, dice.next());

            for (int lobe = 0; lobe < 4; ++lobe)
                glow({centre.x + radius * dice.between(-0.8f, 0.8f),
                      centre.y + radius * dice.between(-0.4f, 0.4f)},
                     radius * dice.between(0.4f, 1.f),
                     colour,
                     strength);
        }
    }

    void sparks(const Box2& box,
                int count,
                Vec2 radii,
                const Rgba& colour,
                std::uint32_t seed)
    {
        auto dice = Dice {seed};

        for (int i = 0; i < count; ++i)
        {
            auto centre = Vec2 {box.x + box.width * dice.next(),
                                box.y + box.height * dice.next()};
            auto radius = dice.between(radii.x, radii.y);
            glow(centre, 5.f * radius, colour, 0.35f);
            canvas.fillCircle(centre, radius, mix(colour, hex(0xffffff), 0.6f));
        }
    }

    // Many strands between two edges of a lock: `spread` apart at the root,
    // fanning out to the tips.
    void hair(const Spine& lock,
              float rootSpread,
              float tipSpread,
              int strands,
              const Tones& tones,
              std::uint32_t seed)
    {
        auto dice = Dice {seed};

        for (int i = 0; i < strands; ++i)
        {
            auto side = strands > 1 ? 2.f * static_cast<float>(i)
                                              / static_cast<float>(strands - 1)
                                          - 1.f
                                    : 0.f;
            auto strand = Spine {};
            auto bend = dice.between(-0.35f, 0.35f);

            for (std::size_t p = 0; p < lock.size(); ++p)
            {
                auto share = static_cast<float>(p) / static_cast<float>(lock.size() - 1);
                const auto& next = lock[std::min(p + 1, lock.size() - 1)];
                const auto& last = lock[p == 0 ? 0 : p - 1];
                auto x = next.x - last.x;
                auto y = next.y - last.y;
                auto size = std::max(std::hypot(x, y), 1e-3f);
                auto spread = (rootSpread + (tipSpread - rootSpread) * share)
                              * (side + bend * std::sin(4.f * share + 3.f * side));
                strand.push_back({lock[p].x - y / size * spread,
                                  lock[p].y + x / size * spread,
                                  lock[p].width * dice.between(0.7f, 1.2f)});
            }

            strand.back().width = 0.5f;
            auto shade = dice.between(-0.25f, 0.35f);
            round(strand,
                  {tones.dark,
                   mix(tones.middle, shade < 0.f ? tones.dark : tones.light, std::abs(shade)),
                   mix(tones.middle, tones.light, dice.between(0.3f, 1.f))});
        }
    }

    // A small face in three-quarter view, `size` from chin to crown; `turn` 1
    // looks to the right and -1 to the left.
    void face(Vec2 middle, float size, float turn, const Tones& skin, const Rgba& eyes)
    {
        auto at = [&](float x, float y)
        { return Vec2 {middle.x + x * size * turn, middle.y + y * size}; };

        lump({at(-0.36f, -0.2f),
              at(-0.2f, -0.5f),
              at(0.2f, -0.5f),
              at(0.36f, -0.15f),
              at(0.33f, 0.16f),
              at(0.12f, 0.5f),
              at(-0.05f, 0.46f),
              at(-0.3f, 0.2f)},
             skin,
             0.12f);

        auto shade = skin.dark.withAlpha(0.75f);
        auto line = mix(skin.dark, hex(0x140808), 0.7f);

        for (auto x: {-0.09f, 0.21f})
        {
            auto eye = at(x, 0.03f);
            canvas.fillEllipse({eye.x - 0.075f * size, eye.y - 0.035f * size, 0.15f * size, 0.08f * size},
                               hex(0xf4efe9));
            canvas.fillCircle({eye.x + 0.015f * size * turn, eye.y}, 0.037f * size, eyes);
            canvas.drawCurve({at(x - 0.09f, 0.02f), at(x, -0.025f), at(x + 0.085f, 0.015f)},
                             0.028f * size,
                             line);
            canvas.drawCurve({at(x - 0.1f, -0.085f), at(x + 0.01f, -0.115f), at(x + 0.09f, -0.08f)},
                             0.022f * size,
                             line.withAlpha(0.8f));
        }

        canvas.drawCurve({at(0.1f, 0.02f), at(0.15f, 0.17f), at(0.09f, 0.19f)}, 0.02f * size, shade);
        canvas.fillEllipse({at(0.08f, 0.f).x - 0.065f * size, middle.y + 0.27f * size, 0.13f * size, 0.05f * size},
                           mix(skin.middle, hex(0xa02a2a), 0.65f));
    }

    // A single-edged blade along the spine: a dark back, a bright edge.
    void blade(const Spine& dabs, const Rgba& dark, const Rgba& bright)
    {
        auto spine = smoothSpine(dabs);
        canvas.fillPolygon(strokeOutline(spine, 1.15f, {}), mix(dark, hex(0x000000), 0.5f));
        canvas.fillPolygon(strokeOutline(spine, 0.95f, {}), dark);
        canvas.fillPolygon(strokeOutline(spine, 0.5f, light * 0.2f), mix(dark, bright, 0.55f));
        canvas.fillPolygon(strokeOutline(spine, 0.16f, light * 0.38f), bright);
    }

    // Softens the brush's edges, lets the light bleed as paint and haze do, and
    // leaves some grain.
    void finish(float softness = 1.3f)
    {
        canvas.blur(softness);
        auto haze = canvas;
        haze.blur(16.f);
        canvas.drawCanvas(haze, canvas.getBounds(), {.tint = {1.f, 1.f, 1.f, 0.34f}});
        canvas.addGrain({.speckle = 0.035f, .blotches = 0.05f, .size = 1.5f});
    }

    Canvas canvas;
    Vec2 light {-0.5f, -0.85f};
};

Tones skinTones()
{
    return {hex(0x9a5a44), hex(0xe0a686), hex(0xffe6cc)};
}

Tones redHair()
{
    return {hex(0x3d0808), hex(0xa81a12), hex(0xff6a3a)};
}

Tones leatherTones()
{
    return {hex(0x1c0f0c), hex(0x54301f), hex(0xa87046)};
}

Canvas drawEmber()
{
    auto easel = Easel {Canvas {1200, 900}};
    auto& canvas = easel.canvas;
    canvas.fillRect(canvas.getBounds(),
                    Paint::linear({0, 0},
                                  {0, 900},
                                  {{0.f, hex(0x8c4a26)},
                                   {0.45f, hex(0xe2a165)},
                                   {0.72f, hex(0xc8672c)},
                                   {1.f, hex(0x2c0f08)}}));
    easel.glow({640, 360}, 520, hex(0xffe9c0), 0.95f);
    easel.billows({0, 0, 1200, 330}, 26, {80, 190}, hex(0x5c2a18), hex(0xf0b478), 0.2f, 3);

    // Far trunks in the haze, then the near dark tree on the left.
    auto dice = Dice {8};

    for (int i = 0; i < 15; ++i)
    {
        auto x = dice.between(0.f, 1200.f);
        auto width = dice.between(10.f, 34.f);
        auto far = dice.next();
        easel.brush({{x + dice.between(-40.f, 40.f), -20, width * 0.6f},
                     {x + dice.between(-14.f, 14.f), 300, width * 0.8f},
                     {x, 700, width * 1.5f}},
                    mix(hex(0x5a2814), hex(0xd89058), far).withAlpha(0.65f));
    }

    easel.glow({640, 330}, 330, hex(0xfff0cf), 0.75f);
    auto bark = Tones {hex(0x140705), hex(0x331409), hex(0x7a3a1c)};
    easel.round({{60, 920, 200}, {110, 640, 120}, {90, 380, 96}, {170, 120, 80}, {150, -40, 70}}, bark);
    easel.round({{100, 430, 60}, {230, 300, 40}, {360, 210, 24}, {470, 180, 6}}, bark);
    easel.round({{230, 300, 26}, {290, 200, 18}, {320, 90, 8}}, bark);
    easel.round({{120, 250, 50}, {30, 130, 30}, {-20, 60, 20}}, bark);
    easel.billows({-40, -60, 420, 250}, 40, {30, 90}, hex(0x1a0805), hex(0x7a2c10), 0.45f, 21);

    // Burning ground.
    easel.billows({0, 690, 1200, 200}, 40, {60, 170}, hex(0x1d0805), hex(0x5a1e0c), 0.45f, 5);
    easel.billows({0, 720, 1200, 110}, 34, {16, 60}, hex(0xff8a24), hex(0xffd36a), 0.5f, 9);
    easel.sparks({0, 120, 1200, 740}, 130, {1, 3.2f}, hex(0xff9a3a), 4);

    // Hair behind her, streaming to the right.
    easel.hair({{612, 190, 22}, {720, 130, 30}, {850, 170, 28}, {960, 110, 22}, {1130, 150, 9}},
               24, 95, 22, redHair(), 31);
    easel.hair({{616, 215, 20}, {700, 250, 26}, {820, 240, 22}, {920, 300, 16}, {1040, 280, 6}},
               20, 60, 14, redHair(), 32);

    auto skin = skinTones();
    auto cloth = Tones {hex(0x4a0d0a), hex(0x96281a), hex(0xd96a3c)};
    auto linen = Tones {hex(0x6d5240), hex(0xc9ab8a), hex(0xfff0d4)};

    // Legs and boots, then the long skirt panels over them.
    easel.round({{570, 520, 78}, {548, 680, 58}, {540, 850, 36}}, skin);
    easel.round({{650, 520, 78}, {676, 680, 58}, {694, 850, 36}}, skin);
    easel.round({{545, 710, 60}, {538, 790, 50}, {526, 885, 46}}, leatherTones());
    easel.round({{682, 710, 60}, {692, 790, 50}, {708, 885, 46}}, leatherTones());
    easel.round({{612, 480, 96}, {606, 620, 112}, {590, 770, 96}, {560, 850, 30}}, cloth);
    easel.round({{640, 490, 40}, {668, 620, 44}, {730, 740, 40}, {800, 790, 8}}, cloth);
    easel.round({{590, 490, 30}, {572, 620, 30}, {540, 720, 6}}, cloth);

    // Trunk, wrapped, with a wide belt.
    easel.lump({{548, 300}, {610, 284}, {676, 300}, {662, 390}, {648, 450}, {664, 510}, {560, 510}, {574, 450}, {560, 390}}, skin);
    easel.lump({{546, 318}, {610, 330}, {678, 318}, {668, 398}, {612, 414}, {556, 398}}, linen);

    for (int i = 0; i < 4; ++i)
    {
        auto y = 340.f + 18.f * static_cast<float>(i);
        canvas.drawCurve({{556, y + 8}, {612, y + 18}, {668, y}}, 3, hex(0x6d5240, 0.7f));
    }

    easel.round({{556, 484, 38}, {612, 500, 42}, {668, 484, 38}}, leatherTones());
    easel.lump({{590, 480}, {612, 474}, {634, 480}, {630, 520}, {612, 530}, {594, 520}},
               {hex(0x5a3a10), hex(0xc99434), hex(0xffe9a0)});

    // Arms out to the sides, bracers, one plated shoulder.
    easel.round({{556, 316, 46}, {494, 410, 38}, {470, 520, 30}, {440, 600, 24}}, skin);
    easel.round({{668, 316, 46}, {734, 404, 38}, {764, 514, 30}, {800, 592, 24}}, skin);
    easel.round({{482, 462, 42}, {468, 530, 38}, {452, 574, 32}}, leatherTones());
    easel.round({{750, 456, 42}, {768, 526, 38}, {788, 568, 32}}, leatherTones());
    easel.lump({{636, 280}, {690, 276}, {724, 316}, {718, 366}, {680, 348}, {650, 322}},
               {hex(0x2a2320), hex(0x80685a), hex(0xf2d8b4)});

    // The two hooked blades hang low, a chain on each.
    for (auto side: {-1.f, 1.f})
    {
        auto x = side < 0.f ? 436.f : 806.f;
        auto shape = Spine {{x - 6.f * side, 560, 13},
                            {x + 22.f * side, 650, 36},
                            {x + 74.f * side, 740, 40},
                            {x + 60.f * side, 830, 28},
                            {x - 6.f * side, 868, 3}};
        easel.blade(shape, hex(0x4a4240), hex(0xffe2b0));
        easel.round({{x - 14.f * side, 580, 26}, {x, 614, 28}}, skin);

        for (int link = 0; link < 11; ++link)
        {
            auto t = static_cast<float>(link) / 10.f;
            canvas.strokeEllipse({x - side * (12.f + 70.f * t) - 7.f,
                                  610.f + 210.f * t - 90.f * t * (1.f - t),
                                  14,
                                  19},
                                 4,
                                 hex(0x3a2a22));
        }
    }

    easel.round({{612, 300, 34}, {612, 262, 32}}, skin);
    easel.face({612, 212}, 104, -1.f, skin, hex(0x4a6a2a));
    easel.hair({{626, 150, 20}, {580, 156, 22}, {556, 210, 16}, {562, 270, 5}}, 10, 14, 7, redHair(), 33);
    easel.hair({{606, 154, 20}, {660, 162, 24}, {676, 220, 16}, {700, 262, 6}}, 10, 18, 7, redHair(), 34);

    easel.glow({612, 860}, 420, hex(0xff7a1e), 0.28f);
    easel.sparks({380, 420, 560, 440}, 40, {1, 3}, hex(0xffb04a), 14);
    easel.finish();
    return std::move(easel.canvas);
}

Canvas drawCrouch()
{
    auto easel = Easel {Canvas {900, 1200}};
    auto& canvas = easel.canvas;
    canvas.fillRect(canvas.getBounds(),
                    Paint::linear({0, 0},
                                  {0, 1200},
                                  {{0.f, hex(0x6a6ea8)},
                                   {0.4f, hex(0xb9b4dc)},
                                   {0.66f, hex(0x5a5488)},
                                   {1.f, hex(0x14122a)}}));
    easel.glow({520, 330}, 480, hex(0xf2ecff), 0.9f);

    // Rows of broken arches, paler further away.
    auto arches = [&](float base, float height, float width, const Rgba& colour, float shift)
    {
        for (int i = -1; i < 6; ++i)
        {
            auto x = shift + width * static_cast<float>(i);
            auto top = base - height;
            auto broken = i % 3 == 1;
            canvas.fillRect({x - 0.13f * width, broken ? top + 0.3f * height : top, 0.26f * width, height},
                            colour);

            if (broken)
                continue;

            auto spring = Points {};

            for (int step = 0; step <= 12; ++step)
            {
                auto angle = pi * static_cast<float>(step) / 12.f;
                spring.push_back({x + 0.5f * width - 0.44f * width * std::cos(angle),
                                  top + 0.1f * height - 0.4f * width * std::sin(angle)});
            }

            canvas.drawPolyline(spring, 0.15f * width, colour);
            canvas.fillRect({x - 0.2f * width, top + 0.06f * height, 0.4f * width, 0.05f * height},
                            mix(colour, hex(0xffffff), 0.12f));
        }
    };

    arches(760, 470, 210, hex(0x9b98c8, 0.7f), 60);
    easel.billows({0, 420, 900, 300}, 22, {70, 170}, hex(0xc9c4ea), hex(0x8a86ba), 0.25f, 3);
    arches(840, 700, 330, hex(0x544f82, 0.9f), -40);
    easel.billows({0, 640, 900, 220}, 18, {60, 160}, hex(0xaaa4d4), hex(0x5c5690), 0.25f, 6);
    easel.round({{40, 1000, 190}, {50, 600, 150}, {20, 100, 170}, {30, -60, 200}},
                {hex(0x16132c), hex(0x2e2a52), hex(0x6a659c)});

    // Wet paving, its joints running to the light, and the light on it.
    canvas.fillRect({0, 850, 900, 350},
                    Paint::linear({0, 850}, {0, 1200}, hex(0x4a4676), hex(0x100e22)));

    for (int i = -7; i <= 7; ++i)
        canvas.drawLine({500.f + 34.f * static_cast<float>(i), 850},
                        {500.f + 170.f * static_cast<float>(i), 1200},
                        3,
                        hex(0x0f0d20, 0.7f));

    for (auto y: {872.f, 902.f, 946.f, 1010.f, 1096.f})
        canvas.drawLine({0, y}, {900, y + 6}, 3, hex(0x0f0d20, 0.7f));

    auto dice = Dice {17};

    for (int i = 0; i < 70; ++i)
    {
        auto x = 520.f + dice.between(-260.f, 260.f);
        auto y = dice.between(860.f, 1190.f);
        auto width = dice.between(20.f, 110.f);
        canvas.fillEllipse({x - 0.5f * width, y, width, dice.between(2.f, 7.f)},
                           hex(0xdcd8ff, dice.between(0.12f, 0.5f)));
    }

    // The fallen guardian, a statue broken at the lower right.
    auto stone = Tones {hex(0x191730), hex(0x4a4870), hex(0xa6a4cc)};
    easel.lump({{600, 1040}, {680, 980}, {800, 970}, {900, 1010}, {920, 1100}, {800, 1130}, {640, 1110}}, stone);
    easel.lump({{560, 1080}, {590, 1020}, {650, 1020}, {674, 1070}, {650, 1120}, {590, 1124}}, stone);
    easel.round({{690, 1000, 60}, {650, 930, 44}, {700, 880, 34}}, stone);
    canvas.drawPolyline({{600, 1052}, {620, 1070}, {612, 1092}}, 4, hex(0x100e20));
    canvas.drawPolyline({{720, 980}, {744, 1020}, {730, 1060}, {760, 1110}}, 5, hex(0x100e20));
    easel.glow({612, 1060}, 40, hex(0xff5a2a), 0.7f);

    auto skin = Tones {hex(0x5c3444), hex(0xcf9688), hex(0xffe6d8)};
    auto armour = Tones {hex(0x17111c), hex(0x5a3a36), hex(0xe0a878)};
    auto cloth = Tones {hex(0x2e0a18), hex(0x7e1c28), hex(0xd4584a)};

    // Hair behind her, falling and blown to the right.
    easel.hair({{452, 480, 24}, {540, 500, 34}, {610, 610, 32}, {600, 740, 26}, {690, 860, 8}},
               24, 80, 20, redHair(), 41);

    // Crouching: the far leg folded under her, the near knee up front.
    easel.round({{480, 800, 96}, {600, 850, 82}, {640, 940, 58}}, skin);
    easel.round({{640, 910, 62}, {600, 990, 54}, {500, 1020, 44}}, armour);
    easel.round({{440, 810, 104}, {320, 790, 88}, {250, 800, 70}}, skin);
    easel.round({{252, 780, 84}, {258, 880, 64}, {250, 990, 46}}, armour);
    easel.round({{262, 1000, 46}, {220, 1014, 40}, {170, 1022, 22}}, armour);
    easel.lump({{216, 770}, {252, 738}, {294, 764}, {288, 822}, {252, 846}, {218, 820}},
               {hex(0x2a1c1c), hex(0xa06a44), hex(0xffdca0)});

    // Skirt panels.
    easel.round({{440, 760, 90}, {420, 870, 100}, {380, 980, 60}, {350, 1050, 8}}, cloth);
    easel.round({{500, 770, 70}, {560, 870, 70}, {560, 980, 40}, {600, 1050, 6}}, cloth);

    // Trunk leaning forward.
    easel.lump({{360, 590}, {430, 566}, {510, 590}, {520, 680}, {520, 780}, {410, 790}, {390, 700}}, skin);
    easel.lump({{352, 606}, {430, 616}, {514, 604}, {512, 690}, {440, 706}, {378, 690}}, armour);
    easel.round({{396, 760, 40}, {460, 780, 46}, {524, 762, 40}}, armour);

    // The left arm reaches forward; the right one holds the blade overhead.
    easel.round({{368, 610, 52}, {286, 670, 42}, {210, 640, 34}, {160, 610, 26}}, skin);
    easel.round({{268, 672, 48}, {214, 646, 42}, {180, 624, 34}}, armour);
    easel.round({{500, 604, 54}, {560, 500, 44}, {530, 380, 36}, {506, 300, 30}}, skin);
    easel.round({{554, 460, 50}, {536, 390, 46}, {520, 340, 36}}, armour);
    easel.lump({{466, 580}, {516, 556}, {562, 584}, {556, 636}, {506, 640}}, armour);

    auto steel = Spine {{380, 250, 16},
                        {520, 280, 26},
                        {640, 270, 50},
                        {760, 330, 58},
                        {830, 460, 44},
                        {846, 590, 4}};
    easel.glow({720, 330}, 210, hex(0xcfd4ff), 0.5f);
    easel.blade(steel, hex(0x4a4c74), hex(0xffffff));

    for (int i = 0; i < 4; ++i)
        canvas.strokeCircle({654.f + 34.f * static_cast<float>(i),
                             284.f + 14.f * static_cast<float>(i * i) * 0.7f},
                            9,
                            4,
                            hex(0x2a2a4c));

    easel.round({{486, 296, 30}, {526, 296, 34}}, skin);

    easel.round({{434, 590, 38}, {426, 548, 36}}, skin);
    easel.face({418, 496}, 116, -1.f, skin, hex(0x3a6a8a));
    easel.hair({{440, 428, 24}, {390, 432, 26}, {360, 490, 18}, {350, 570, 5}}, 12, 20, 8, redHair(), 42);
    easel.hair({{430, 430, 24}, {484, 446, 28}, {494, 530, 22}, {530, 640, 6}}, 12, 26, 9, redHair(), 43);

    easel.sparks({80, 300, 760, 800}, 50, {1, 2.6f}, hex(0xc8c4ff), 44);
    easel.finish();
    return std::move(easel.canvas);
}

Canvas drawSky()
{
    auto easel = Easel {Canvas {1200, 900}};
    auto& canvas = easel.canvas;
    canvas.fillRect(canvas.getBounds(),
                    Paint::linear({100, 0},
                                  {900, 900},
                                  {{0.f, hex(0x8a4fd0)},
                                   {0.35f, hex(0x5a7cf4)},
                                   {0.7f, hex(0x1446d8)},
                                   {1.f, hex(0x050c50)}}));
    easel.billows({-50, -50, 900, 420}, 44, {70, 180}, hex(0xd48af0), hex(0x7a3cc4), 0.33f, 2);
    easel.billows({0, 420, 1200, 480}, 40, {60, 180}, hex(0x1a90ff), hex(0x0a2ab8), 0.35f, 7);
    easel.glow({330, 260}, 430, hex(0xffffff), 1.f);
    easel.glow({700, 420}, 360, hex(0xa8e4ff), 0.7f);
    easel.billows({120, 120, 560, 300}, 18, {40, 120}, hex(0xffffff), hex(0xf0c8ff), 0.35f, 12);

    // Streaks of wind along the leap.
    auto dice = Dice {5};

    for (int i = 0; i < 36; ++i)
    {
        auto x = dice.between(-100.f, 900.f);
        auto y = dice.between(150.f, 950.f);
        auto reach = dice.between(160.f, 480.f);
        easel.brush({{x, y, 1}, {x + 0.5f * reach, y - 0.26f * reach, dice.between(2.f, 9.f)}, {x + reach, y - 0.4f * reach, 1}},
                    hex(0xffffff, dice.between(0.08f, 0.35f)));
    }

    auto hairTones = Tones {hex(0x6a78c8), hex(0xd4dcff), hex(0xffffff)};
    auto skin = Tones {hex(0xa86a8a), hex(0xf6c8c0), hex(0xfff2ea)};
    auto pink = Tones {hex(0x8a1f78), hex(0xf07ac0), hex(0xffe0f2)};
    auto blue = Tones {hex(0x10206a), hex(0x3a62d8), hex(0xb4d8ff)};

    // She leaps to the upper left, hair and ribbons trailing down right.
    easel.hair({{470, 300, 26}, {580, 330, 36}, {720, 300, 34}, {860, 370, 26}, {1040, 330, 8}},
               24, 100, 24, hairTones, 51);
    easel.round({{600, 480, 30}, {760, 500, 40}, {880, 600, 34}, {1010, 590, 6}}, pink);
    easel.round({{590, 500, 24}, {720, 570, 34}, {800, 690, 28}, {930, 740, 5}}, blue);

    easel.round({{600, 540, 70}, {720, 600, 56}, {820, 700, 38}, {880, 790, 24}}, skin);
    easel.round({{780, 660, 52}, {836, 726, 44}, {890, 806, 30}}, blue);
    easel.round({{570, 560, 72}, {610, 690, 58}, {540, 780, 40}, {470, 830, 24}}, skin);
    easel.round({{590, 740, 54}, {530, 792, 44}, {456, 842, 28}}, blue);

    // Skirt like an open flower.
    for (int i = 0; i < 7; ++i)
    {
        auto t = static_cast<float>(i) / 6.f;
        auto angle = pi * (0.12f + 0.62f * t);
        auto reach = 175.f + 35.f * std::sin(7.f * t);
        easel.round({{560, 490, 46},
                     {560 + 0.6f * reach * std::cos(angle), 490 + 0.6f * reach * std::sin(angle), 74},
                     {560 + reach * std::cos(angle), 490 + reach * std::sin(angle), 30}},
                    i % 2 == 0 ? pink : blue);
    }

    easel.lump({{470, 390}, {540, 366}, {590, 400}, {604, 470}, {570, 510}, {516, 500}, {486, 450}}, pink);
    easel.round({{498, 476, 24}, {548, 496, 30}, {600, 470, 24}}, blue);

    // The sword is longer than the picture is high.
    canvas.drawLine({250, 60}, {1090, 640}, 26, hex(0x9ad0ff, 0.35f));
    easel.blade({{180, 12, 3}, {330, 116, 18}, {520, 250, 21}, {640, 332, 20}}, hex(0x5a78c0), hex(0xffffff));
    easel.round({{640, 332, 16}, {760, 414, 16}, {860, 482, 15}}, {hex(0x1c1444), hex(0x4a3a8c), hex(0xc0b0ff)});
    easel.round({{618, 356, 10}, {644, 334, 20}, {668, 300, 10}}, {hex(0x6a4a10), hex(0xe0b04a), hex(0xfff0c0)});

    easel.round({{486, 400, 40}, {560, 330, 32}, {664, 344, 26}}, skin);
    easel.round({{580, 410, 40}, {680, 440, 32}, {748, 408, 26}}, skin);
    easel.round({{600, 420, 42}, {660, 436, 38}, {700, 428, 32}}, blue);

    easel.round({{506, 386, 30}, {488, 356, 30}}, skin);
    easel.face({462, 306}, 100, -1.f, skin, hex(0x3048d0));
    easel.hair({{486, 246, 22}, {436, 244, 24}, {404, 300, 16}, {396, 370, 5}}, 10, 18, 8, hairTones, 52);
    easel.hair({{476, 246, 22}, {530, 266, 24}, {540, 340, 14}, {570, 390, 5}}, 10, 20, 7, hairTones, 53);

    // Dark leaves in the corner, full of light points.
    for (int i = 0; i < 90; ++i)
    {
        auto x = dice.between(640.f, 1230.f);
        auto y = 900.f - (x - 640.f) * dice.between(0.f, 1.05f);
        auto angle = dice.between(0.f, 2.f * pi);
        auto size = dice.between(18.f, 52.f);
        easel.brush({{x, y, 1},
                     {x + 0.5f * size * std::cos(angle), y + 0.5f * size * std::sin(angle), 0.42f * size},
                     {x + size * std::cos(angle), y + size * std::sin(angle), 1}},
                    mix(hex(0x02041c), hex(0x101c6a), dice.next()));
    }

    easel.sparks({800, 420, 400, 470}, 110, {1, 4}, hex(0x7ab8ff), 61);
    easel.sparks({0, 0, 1200, 900}, 50, {1, 3}, hex(0xffffff), 62);
    easel.finish();
    return std::move(easel.canvas);
}

Canvas drawWing()
{
    auto easel = Easel {Canvas {1200, 900}};
    auto& canvas = easel.canvas;
    canvas.fillRect(canvas.getBounds(),
                    Paint::linear({0, 0},
                                  {1200, 900},
                                  {{0.f, hex(0x0a2438)},
                                   {0.4f, hex(0x2f86a8)},
                                   {0.7f, hex(0x9ae0ea)},
                                   {1.f, hex(0x0e4c74)}}));
    easel.glow({760, 330}, 500, hex(0xf0ffff), 0.95f);
    easel.billows({0, 0, 420, 900}, 50, {40, 130}, hex(0x04121e), hex(0x1a6a86), 0.4f, 3);
    easel.billows({350, 640, 850, 260}, 28, {60, 160}, hex(0x0c4a70), hex(0x6accd8), 0.35f, 4);
    easel.sparks({0, 60, 420, 700}, 60, {1, 4}, hex(0x6adcf0), 5);

    // The wing: fingers of bone fan out from the shoulder, skin hung between.
    auto root = Vec2 {660, 330};
    auto tips = Points {{600, -60}, {800, -50}, {1000, 0}, {1140, 130}, {1190, 320}, {1150, 520}, {1030, 690}, {870, 780}};
    auto elbow = [&](Vec2 tip, float share)
    {
        // The fingers bow upwards.
        auto way = tip - root;
        return root + way * share + Vec2 {way.y, -way.x} * (0.16f * share * (1.f - share) * 4.f);
    };

    for (std::size_t i = 0; i + 1 < tips.size(); ++i)
    {
        auto membrane = Points {};

        for (int s = 0; s <= 10; ++s)
            membrane.push_back(elbow(tips[i], static_cast<float>(s) / 10.f));

        // The hem sags inwards between two fingers.
        auto middle = (tips[i] + tips[i + 1]) * 0.5f;
        membrane.push_back(middle + (root - middle) * 0.13f);

        for (int s = 10; s >= 0; --s)
            membrane.push_back(elbow(tips[i + 1], static_cast<float>(s) / 10.f));

        canvas.fillPolygon(membrane,
                           Paint::radial(root,
                                         680,
                                         {{0.f, hex(0x0c2a40, 0.95f)},
                                          {0.45f, hex(0x4aa6c0, 0.72f)},
                                          {1.f, hex(0xe0ffff, 0.6f)}}));

        for (auto share: {0.3f, 0.6f})
        {
            auto vein = Points {};

            for (int s = 1; s <= 8; ++s)
            {
                auto t = static_cast<float>(s) / 9.f;
                auto a = elbow(tips[i], t);
                vein.push_back(a + (elbow(tips[i + 1], t) - a) * share);
            }

            canvas.drawCurve(vein, 2, hex(0x0a3a54, 0.5f));
        }
    }

    auto bone = Tones {hex(0x04101a), hex(0x1c4258), hex(0xa8e8f4)};

    for (auto tip: tips)
    {
        auto a = elbow(tip, 0.35f);
        auto b = elbow(tip, 0.7f);
        easel.round({{root.x, root.y, 22}, {a.x, a.y, 15}, {b.x, b.y, 9}, {tip.x, tip.y, 3}}, bone);
    }

    auto plate = Tones {hex(0x04070e), hex(0x1c2a3c), hex(0x8ac0d8)};
    auto red = Tones {hex(0x2c0408), hex(0xa01a1c), hex(0xff7a5a)};
    auto skin = Tones {hex(0x5a3a48), hex(0xd8a898), hex(0xffeade)};

    easel.hair({{560, 190, 26}, {500, 260, 34}, {440, 250, 30}, {360, 330, 22}, {290, 310, 6}},
               22, 70, 18, redHair(), 71);

    // Legs apart, in plates.
    easel.round({{530, 610, 96}, {470, 750, 76}, {440, 940, 58}}, plate);
    easel.round({{620, 610, 96}, {690, 750, 76}, {730, 940, 58}}, plate);

    for (auto x: {464.f, 696.f})
        easel.lump({{x - 44, 730}, {x, 690}, {x + 44, 730}, {x + 30, 792}, {x, 820}, {x - 30, 792}}, plate);

    // Trunk: a ribbed breastplate, a red sash, tassets.
    easel.lump({{490, 330}, {570, 304}, {664, 328}, {668, 440}, {636, 540}, {514, 540}, {488, 440}}, plate);

    for (int i = 0; i < 4; ++i)
    {
        auto y = 440.f + 26.f * static_cast<float>(i);
        canvas.drawCurve({{508, y}, {576, y + 18}, {646, y}}, 4, hex(0x8ac0d8, 0.55f));
    }

    easel.round({{500, 560, 40}, {576, 580, 44}, {656, 560, 40}}, red);
    easel.round({{600, 580, 44}, {640, 690, 46}, {610, 800, 36}, {650, 880, 6}}, red);

    for (auto x: {500.f, 650.f})
        easel.lump({{x - 40, 570}, {x + 40, 570}, {x + 34, 650}, {x, 690}, {x - 34, 650}}, plate);

    // Spiked shoulders.
    for (auto side: {-1.f, 1.f})
    {
        auto x = 576.f + 100.f * side;

        for (int i = 0; i < 3; ++i)
        {
            auto step = static_cast<float>(i);
            easel.brush({{x + side * 10.f, 350.f + 16.f * step, 30},
                         {x + side * (60.f + 6.f * step), 320.f + 34.f * step, 16},
                         {x + side * (104.f + 4.f * step), 270.f + 52.f * step, 1}},
                        hex(0x0a1420));
        }

        easel.lump({{x - 46, 330}, {x, 298}, {x + 46, 330}, {x + 44, 384}, {x, 404}, {x - 44, 384}}, plate);
        canvas.drawCurve({{x - 40, 352}, {x, 334}, {x + 40, 352}}, 4, hex(0xd8283a, 0.9f));
    }

    // Both hands on the long blade across the body.
    easel.round({{478, 380, 56}, {400, 450, 46}, {452, 520, 38}, {500, 500, 30}}, plate);
    easel.round({{676, 380, 56}, {760, 470, 46}, {716, 560, 38}, {660, 560, 30}}, plate);
    easel.brush({{120, 306, 30}, {420, 450, 60}, {760, 610, 60}, {960, 712, 20}}, hex(0x5ae0ff, 0.22f));
    easel.blade({{90, 296, 3}, {240, 366, 28}, {430, 456, 32}, {520, 500, 26}}, hex(0x1a5a9a), hex(0xd8ffff));
    easel.round({{520, 500, 18}, {640, 556, 18}, {720, 594, 16}}, {hex(0x1a0808), hex(0x5a2020), hex(0xc87a5a)});
    easel.round({{506, 540, 12}, {526, 502, 26}, {548, 462, 12}}, bone);
    easel.round({{530, 506, 32}, {556, 518, 32}}, plate);
    easel.round({{630, 550, 32}, {656, 564, 32}}, plate);

    easel.round({{576, 320, 38}, {572, 280, 36}}, skin);
    easel.face({566, 222}, 112, -1.f, skin, hex(0x38b8d8));
    easel.hair({{590, 154, 24}, {534, 160, 26}, {508, 220, 16}, {494, 292, 5}}, 12, 18, 8, redHair(), 72);
    easel.hair({{580, 156, 24}, {630, 176, 26}, {636, 246, 18}, {660, 310, 5}}, 12, 20, 8, redHair(), 73);

    // A horned circlet.
    for (auto side: {-1.f, 1.f})
        easel.round({{572 + 34 * side, 172, 18}, {572 + 70 * side, 120, 13}, {572 + 62 * side, 60, 3}}, plate);

    easel.finish();
    return std::move(easel.canvas);
}

Canvas drawMist()
{
    auto easel = Easel {Canvas {1200, 900}};
    auto& canvas = easel.canvas;
    canvas.fillRect(canvas.getBounds(),
                    Paint::linear({0, 0},
                                  {1200, 900},
                                  {{0.f, hex(0x8cc4ec)},
                                   {0.45f, hex(0xf2fbff)},
                                   {0.75f, hex(0xc4e8f4)},
                                   {1.f, hex(0x5aa4cc)}}));
    easel.glow({760, 380}, 520, hex(0xffffff), 1.f);
    easel.billows({0, 0, 1200, 900}, 46, {80, 200}, hex(0xffffff), hex(0x9cd0ea), 0.3f, 3);

    // The swirl: long strokes that wind around her.
    auto dice = Dice {6};

    for (int i = 0; i < 46; ++i)
    {
        auto start = dice.between(0.f, 2.f * pi);
        auto reach = dice.between(220.f, 620.f);
        auto turn = dice.between(0.7f, 1.7f);
        auto swirl = Spine {};

        for (int s = 0; s <= 6; ++s)
        {
            auto t = static_cast<float>(s) / 6.f;
            auto angle = start + turn * t;
            auto radius = reach * (1.f - 0.25f * t);
            swirl.push_back({470.f + radius * std::cos(angle),
                             480.f + 0.72f * radius * std::sin(angle),
                             dice.between(8.f, 34.f) * std::sin(pi * t) + 1.f});
        }

        easel.brush(swirl,
                    mix(hex(0xffffff), hex(0x4a98cc), dice.next()).withAlpha(dice.between(0.12f, 0.4f)));
    }

    auto hairTones = Tones {hex(0x16407c), hex(0x5c9ad0), hex(0xe6f6ff)};
    auto robe = Tones {hex(0x22609e), hex(0x9accec), hex(0xffffff)};
    auto deep = Tones {hex(0x0c2c64), hex(0x2c74bc), hex(0xb0e0fc)};
    auto skin = Tones {hex(0x8a90b0), hex(0xf0dcd8), hex(0xffffff)};

    // Hair as long as she is, drawn into the swirl on the left.
    easel.hair({{430, 200, 26}, {340, 260, 40}, {240, 400, 42}, {200, 580, 36}, {280, 760, 26}, {420, 850, 8}},
               24, 80, 26, hairTones, 81);

    // The robe opens downwards and blows away to the left.
    for (int i = 0; i < 9; ++i)
    {
        auto t = static_cast<float>(i) / 8.f;
        auto x = 260.f + 420.f * t;
        easel.round({{440.f + 60.f * t, 440, 40},
                     {390.f + 170.f * t, 620, 74},
                     {x, 800, 84},
                     {x - 90.f, 930, 40}},
                    i % 3 == 1 ? deep : robe);
    }

    easel.lump({{400, 330}, {470, 300}, {548, 326}, {552, 420}, {520, 490}, {426, 490}, {400, 420}}, robe);
    easel.round({{420, 470, 34}, {474, 484, 40}, {530, 468, 34}}, deep);
    canvas.drawCurve({{440, 310}, {480, 400}, {470, 470}}, 7, hex(0x3a78b0, 0.8f));
    canvas.drawCurve({{516, 312}, {486, 390}, {474, 470}}, 7, hex(0x3a78b0, 0.8f));

    // One arm up with a wide sleeve, a ball of light above the hand.
    easel.round({{536, 344, 58}, {630, 300, 66}, {700, 330, 110}, {716, 440, 60}, {760, 520, 8}}, robe);
    easel.round({{640, 300, 34}, {730, 240, 26}, {776, 196, 20}}, skin);
    easel.glow({806, 150}, 150, hex(0xffffff), 1.f);
    easel.glow({806, 150}, 60, hex(0x8ae0ff), 0.9f);
    canvas.strokeCircle({806, 150}, 44, 4, hex(0x5ab8e8, 0.8f));

    // The other holds a closed fan at her side.
    easel.round({{412, 344, 58}, {350, 430, 70}, {330, 540, 100}, {300, 640, 30}}, robe);
    easel.round({{350, 540, 28}, {380, 580, 22}}, skin);
    easel.round({{372, 566, 14}, {430, 640, 20}, {476, 706, 24}}, deep);

    easel.round({{474, 318, 34}, {470, 282, 32}}, skin);
    easel.face({468, 230}, 106, 1.f, skin, hex(0x2a70c0));
    easel.hair({{452, 164, 24}, {506, 170, 24}, {526, 230, 14}, {536, 320, 5}}, 10, 16, 8, hairTones, 82);
    easel.hair({{470, 164, 24}, {414, 184, 28}, {402, 270, 22}, {372, 380, 8}}, 12, 26, 9, hairTones, 83);
    canvas.drawCurve({{420, 190}, {470, 180}, {520, 194}}, 6, hex(0xe8c868));
    easel.lump({{462, 172}, {470, 160}, {478, 172}, {470, 190}}, {hex(0x1c4a86), hex(0x4ab0f0), hex(0xffffff)});

    easel.billows({0, 760, 1200, 150}, 24, {60, 150}, hex(0xffffff), hex(0xc4e8f8), 0.4f, 8);
    easel.sparks({100, 60, 1000, 760}, 70, {1, 3.5f}, hex(0xffffff), 9);
    easel.finish(1.6f);
    return std::move(easel.canvas);
}
} // namespace

bool isPortrait(TabletArt art)
{
    return art == TabletArt::Crouch;
}

Canvas drawTabletArt(TabletArt art)
{
    switch (art)
    {
        case TabletArt::Ember:
            return drawEmber();
        case TabletArt::Crouch:
            return drawCrouch();
        case TabletArt::Sky:
            return drawSky();
        case TabletArt::Wing:
            return drawWing();
        case TabletArt::Mist:
            return drawMist();
    }

    return drawEmber();
}

TabletParts addTablet(StageBuilder& builder, const TabletOptions& options)
{
    using namespace Shapes;

    // Lying on its long side; a portrait one is the same turned on its end.
    constexpr auto width = 0.262f;
    constexpr auto height = 0.21f;
    constexpr auto depth = 0.017f;
    auto portrait = isPortrait(options.art);

    auto parts = TabletParts {};
    parts.size = portrait ? Vec3 {height, width, depth} : Vec3 {width, height, depth};
    parts.root = builder.group("Tablet", options.placement, options.parent);
    auto middle = Vec3 {0.f, 0.5f * parts.size.y, 0.f};
    auto turned = builder.group(
        "TabletBody", at(middle, turnZ(portrait ? 90.f : 0.f)), parts.root);

    auto rubber = builder.material(Materials::rubber(builder, {0.02f, 0.021f, 0.022f}));
    auto black = builder.material(Materials::mattePlastic(builder));

    // The case: a shallow tray with a raised soft rim and buttons moulded in.
    auto tray = extrude(rectangleOutline({width, height}, 0.017f, 10),
                        depth - 0.005f,
                        {.edge = 0.004f, .edgeSegments = 4});
    auto shell = transformed(std::move(tray), at({0.f, 0.f, -0.0025f}));
    auto loop = Vector<Vec3> {};

    for (auto point: rectangleOutline({width - 0.0105f, height - 0.0105f}, 0.0125f, 10))
        loop.add({point.x, point.y, 0.004f});

    append(shell, sweep(loop, 0.0048f, {.smooth = false, .closed = true, .around = 20}));

    for (auto x: {0.052f, 0.071f})
        append(shell,
               transformed(roundedBox({0.015f, 0.0036f, 0.0052f}, 0.0014f),
                           at({x, 0.5f * height, 0.f})));

    builder.add("Case", std::move(shell), rubber, {}, turned);

    // Glass from edge to edge, the lit picture in it, the round button on the
    // short side.
    auto glass = extrude(rectangleOutline({width - 0.0165f, height - 0.0165f}, 0.009f, 8),
                         0.002f,
                         {.edge = 0.0005f});
    builder.add("Glass",
                mapPlanar(std::move(glass), {0.f, 0.f, 1.f}),
                builder.material(Materials::screenGlass(builder)),
                at({0.f, 0.f, 0.0052f}),
                turned);

    auto screen = Vec2 {0.1985f, 0.1489f};
    auto art = toScreenImage(drawTabletArt(options.art),
                             "TabletArt" + std::to_string(static_cast<int>(options.art)),
                             options.brightness);
    auto lit = screenMaterial(builder, std::move(art));
    parts.screen = builder.add("Screen",
                               portrait ? makePanel(screen.y, screen.x)
                                        : makePanel(screen.x, screen.y),
                               lit,
                               at(middle + Vec3 {0.f, 0.f, 0.0064f}),
                               parts.root);

    auto button = 0.5f * width - 0.0205f;
    builder.add("HomeButton",
                transformed(ring(0.0056f, 0.0048f, 40), at({}, turnX(90.f))),
                builder.material("ButtonRing", {0.05f, 0.05f, 0.052f}, 0.35f),
                at({button, 0.f, 0.00635f}),
                turned);
    builder.add("ButtonMark",
                frame({0.0036f, 0.0036f}, 0.0004f, 0.0002f, 0.f),
                builder.material("ButtonMark", {0.25f, 0.25f, 0.26f}, 0.4f),
                at({button, 0.f, 0.0064f}),
                turned);

    // The camera's hole in the back of the case.
    auto hole = merged({transformed(torus(0.0062f, 0.0011f, {.segments = 36, .around = 10}),
                                    at({}, turnX(90.f)))});
    auto corner = Vec3 {-0.5f * width + 0.026f, 0.5f * height - 0.024f, -0.0086f};
    builder.add("CameraRim", std::move(hole), rubber, at(corner), turned);
    builder.add("CameraHole",
                transformed(disc(0.0056f), at({}, turnX(-90.f))),
                black,
                at(corner + Vec3 {0.f, 0.f, -0.0002f}),
                turned);
    builder.add("CameraLens",
                transformed(disc(0.0026f), at({}, turnX(-90.f))),
                builder.material(Materials::screenGlass(builder)),
                at(corner + Vec3 {0.f, 0.f, -0.0006f}),
                turned);

    auto half = 0.5f * parts.size.x;
    parts.gripRight = builder.group("GripRight", at({half, middle.y, 0.f}), parts.root);
    parts.gripLeft =
        builder.group("GripLeft", at({-half, middle.y, 0.f}, turnZ(180.f)), parts.root);
    parts.gripBottom = builder.group("GripBottom", at({}, turnZ(-90.f)), parts.root);
    return parts;
}
} // namespace Avenger::Props
