#include "Film/Characters/CageFace.h"
#include "Film/Characters/CastHeads.h"
#include "Film/Characters/FacePose.h"
#include "Film/Core/Shapes.h"
#include "Film/Core/Stage.h"
#include "Film/Core/Take.h"
#include "Film/Kit/Materials/Materials.h"

#include <algorithm>
#include <cmath>
#include <iterator>
#include <numbers>

// The singer's face made from a cage (CageFace.h), 0.6 m apart: at rest and
// singing in plain grey, then the same with skin, and between the two.
namespace Avenger
{
namespace
{
using namespace Characters;

enum class Dress
{
    Clay,
    Skin,

    // With the singer's hair, brows and glasses, which fit as they are.
    Everything
};

struct Shown
{
    float open = 0.f;
    Dress dress = Dress::Clay;
    Vec2 gaze;
};

constexpr Shown shown[] = {{0.f, Dress::Clay},
                           {1.f, Dress::Clay},
                           {0.f, Dress::Skin},
                           {0.8f, Dress::Everything, {-16.f, 0.f}},
                           {0.3f, Dress::Everything, {20.f, -4.f}}};
constexpr auto spacing = 0.6f;
constexpr auto headHeight = 1.4f;

Vec3 placeOf(int index)
{
    return {spacing * static_cast<float>(index), headHeight, 0.f};
}

struct GalleryLights
{
    // For the plain views, and for the two that are set beside the footage.
    NodeHandle plain, atWindow, inBooth;
};

GalleryLights& lights()
{
    static auto handles = GalleryLights {};
    return handles;
}

class CageFaceGallery final : public Stage
{
public:
    void build(StageBuilder& builder) override
    {
        auto grey = builder.material(Materials::studioGrey(builder));
        auto clay = builder.material("Clay", {0.42f, 0.42f, 0.42f}, 0.55f);
        auto middle = 0.5f * spacing * static_cast<float>(std::size(shown) - 1);
        builder.add("Ground", makeFloor(9.f, 8.f), grey, at({middle, 0.f, 0.f}));
        builder.add("Backdrop", makeBox({9.f, 4.f, 0.05f}), grey, at({middle, 2.f, -1.6f}));

        auto options = castHead(CastMember::Vocalist);
        options.bust = true;
        auto surface = HeadSurface {options.shape, options.age};
        auto skin = builder.material(Materials::skin(
            builder,
            {.tone = options.skinTone, .variation = 0.5f, .shine = options.skinShine + 0.2f}));

        for (const auto& face: shown)
        {
            options.name = "CageHead" + std::to_string(heads.size());
            auto head = addHead(builder, options, at(placeOf(heads.size())));
            auto isClay = face.dress == Dress::Clay;
            hideOld(builder, head, face.dress);
            builder.add("CageFace",
                        makeCageFace(surface, {.open = face.open, .isPainted = !isClay}),
                        isClay ? clay : skin,
                        {},
                        head.root);
            heads.add(head);
        }

        lights().plain = builder.group("PlainLights");
        lights().atWindow = builder.group("WindowLights");
        lights().inBooth = builder.group("BoothLights");
        builder.sun({.name = "Key", .colour = {1.f, 0.95f, 0.88f}, .intensity = 4.2f, .size = 0.06f},
                    {0.55f, -0.75f, -0.8f},
                    lights().plain);
        builder.sun({.name = "Fill",
                     .colour = {0.82f, 0.9f, 1.f},
                     .intensity = 0.7f,
                     .castsShadows = false},
                    {-0.8f, -0.1f, -0.7f},
                    lights().plain);
        builder.sun({.name = "Window",
                     .colour = {1.f, 0.97f, 0.92f},
                     .intensity = 8.f,
                     .size = 0.25f,
                     .isOn = false},
                    {-0.25f, -0.62f, -0.8f},
                    lights().atWindow);
        builder.sun({.name = "Lamp",
                     .colour = {1.f, 0.96f, 0.88f},
                     .intensity = 4.f,
                     .size = 0.12f,
                     .isOn = false},
                    {-0.25f, -0.95f, -0.62f},
                    lights().inBooth);
        builder.setEnvironment({}, 0.45f);
    }

    void pose(double, StagePose& pose) const override
    {
        for (int i = 0; i < heads.size(); ++i)
        {
            auto face = FacePose {};
            face.jawOpen = shown[i].open * cageJawDegrees / HeadSurface::jawDegrees;
            face.gaze = shown[i].gaze;
            applyFacePose(pose, heads[i], face);
        }

        for (auto node: hidden)
            pose.hide(node);
    }

private:
    // Eyes, teeth, ears and bust are today's; the skin and what grows on it
    // goes, but for the brows.
    void hideOld(StageBuilder& builder, const HeadParts& head, Dress dress)
    {
        static constexpr const char* kept[] = {
            "EyeLeft", "EyeRight", "UpperTeeth", "UpperGums", "Jaw", "Bust", "EarLeft", "EarRight"};
        const auto& nodes = builder.getModel().nodes;

        if (dress == Dress::Everything)
        {
            for (const auto* parts: {&head.lowerFace, &head.upperFace[0], &head.upperFace[1]})
                for (auto part: *parts)
                    if (!nodes[part.index].name.starts_with("Brow"))
                        hidden.add(part);

            return;
        }

        for (auto child: nodes[head.root.index].children)
        {
            const auto& name = nodes[child].name;
            auto isKept = std::any_of(std::begin(kept),
                                      std::end(kept),
                                      [&](const char* one) { return name == one; });

            if (!isKept || (dress == Dress::Clay && name.starts_with("Ear")))
                hidden.add(NodeHandle {child});
        }
    }

    Vector<HeadParts> heads;
    Vector<NodeHandle> hidden;
};

template <int index>
CameraPose front(double)
{
    auto head = placeOf(index);
    return {.eye = head + Vec3 {0.f, 0.04f, 0.95f},
            .target = head + Vec3 {0.f, 0.045f, 0.f},
            .fieldOfView = 17.f};
}

// From `degrees` to his left, at a point given in millimetres from his origin.
CameraPose closeUp(int index, float degrees, const Vec3& target, float roll, float fieldOfView)
{
    auto turn = degrees * std::numbers::pi_v<float> / 180.f;
    auto aim = placeOf(index) + target * 0.001f;
    return {.eye = aim + Vec3 {std::sin(turn), 0.02f, std::cos(turn)} * 0.45f,
            .target = aim,
            .roll = roll,
            .fieldOfView = fieldOfView};
}

// As in the film's panel at 67.78 s.
CameraPose windowCamera(double)
{
    return closeUp(3, -31.f, {-20.f, 33.f, 84.f}, 9.f, 20.f);
}

// As at 105.04 s, the panel at the top right.
CameraPose boothCamera(double)
{
    return closeUp(4, 27.f, {24.f, 26.f, 73.f}, 6.f, 14.f);
}

void windowLight(double, StagePose& pose)
{
    pose.switchOff(lights().plain);
    pose.switchOn(lights().atWindow);
}

void boothLight(double, StagePose& pose)
{
    pose.switchOff(lights().plain);
    pose.switchOn(lights().inBooth);
}

Look windowLook()
{
    auto look = Look {};
    look.exposure = 1.5f;
    look.grade.contrast = 1.1f;
    look.grade.saturation = 0.75f;
    look.bloom = 0.1f;
    return look;
}

Look boothLook()
{
    auto look = Look {};
    look.exposure = 0.8f;
    look.grade.contrast = 1.15f;
    look.grade.saturation = 0.6f;
    look.grade.tint = {0.98f, 1.f, 0.96f};
    return look;
}

AVENGER_STAGE("characters/cage-face", CageFaceGallery)
AVENGER_TAKE_BLOCKED("characters/cage-face-window",
                     "characters/cage-face",
                     windowLight,
                     windowCamera,
                     windowLook())
AVENGER_TAKE_BLOCKED("characters/cage-face-booth",
                     "characters/cage-face",
                     boothLight,
                     boothCamera,
                     boothLook())
AVENGER_TAKE("characters/cage-face-rest", "characters/cage-face", front<2>, Look {})
AVENGER_TAKE("characters/cage-face-singing", "characters/cage-face", front<3>, Look {})
} // namespace
} // namespace Avenger
