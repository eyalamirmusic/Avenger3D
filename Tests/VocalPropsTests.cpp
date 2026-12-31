#include "Film/Core/Stage.h"
#include "Film/Core/Take.h"
#include "Film/Props/MicStands.h"
#include "Film/Props/Tablets.h"
#include "Film/Props/WallArt.h"

#include <NanoTest/NanoTest.h>

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <string>

#include "Film/Kit/Canvas/CanvasSurface.h"

using namespace nano;
using namespace Avenger;
using namespace Avenger::Props;

namespace
{
// Builds one thing on a stage of its own, to measure it.
class LoneStage final : public Stage
{
public:
    explicit LoneStage(std::function<void(StageBuilder&)> buildToUse)
        : buildIt(std::move(buildToUse))
    {
    }

    void build(StageBuilder& builder) override { buildIt(builder); }
    void pose(double, StagePose&) const override {}

private:
    std::function<void(StageBuilder&)> buildIt;
};

struct Measured
{
    explicit Measured(std::function<void(StageBuilder&)> build)
        : stage("test", std::make_unique<LoneStage>(std::move(build)))
        , pose(stage.poseAt(0.0))
    {
        const auto& model = stage.getModel();

        for (int i = 0; i < model.nodes.size(); ++i)
        {
            auto mesh = model.nodes[i].meshIndex;

            if (mesh < 0)
                continue;

            for (const auto& primitive: model.meshes[mesh].primitives)
            {
                triangles += primitive.indices.size() / 3;

                for (const auto& vertex: primitive.vertices)
                    bounds.include(
                        transformPoint(pose.worldMatrixOf(i), vertex.position));
            }
        }
    }

    Vec3 place(NodeHandle node, const Vec3& point = {}) const
    {
        return transformPoint(pose.worldMatrixOf(node.index), point);
    }

    BuiltStage stage;
    EACPModels::EvaluatedPose pose;
    EACPModels::Bounds bounds;
    int triangles = 0;
};

bool isNear(const Vec3& a, const Vec3& b, float allowed = 1e-3f)
{
    return length(a - b) < allowed;
}

void report(const std::string& name, const Measured& measured)
{
    auto size = measured.bounds.maximum - measured.bounds.minimum;
    std::cout << name << ": " << measured.triangles << " triangles, " << size.x << " x "
              << size.y << " x " << size.z << "\n";
}
} // namespace

auto microphonesAreTheirSize = test("VocalProps/microphonesAreTheirSizeAndUnderBudget") = []
{
    struct Expected
    {
        MicrophoneKind kind;
        const char* name;
        float height;
    };

    for (auto expected: {Expected {MicrophoneKind::Silver, "silver", 0.21f},
                         Expected {MicrophoneKind::Dark, "dark", 0.164f},
                         Expected {MicrophoneKind::Pencil, "pencil", 0.06f}})
        for (auto grille: {Grille::Woven, Grille::Textured})
        {
            auto parts = MicrophoneParts {};
            auto measured = Measured {[&](StageBuilder& builder)
                                      {
                                          parts = addMicrophone(builder,
                                                                expected.kind,
                                                                {.grille = grille});
                                      }};
            report(expected.name, measured);

            auto size = measured.bounds.maximum - measured.bounds.minimum;
            check(std::abs(size.y - expected.height) < 0.006f);
            check(measured.triangles < (grille == Grille::Woven ? 150000 : 60000));

            for (auto node: {parts.root, parts.body, parts.mount, parts.capsule, parts.socket})
                check(node.isValid());

            check(isNear(measured.place(parts.capsule), parts.capsulePosition));
            check(isNear(measured.place(parts.socket), parts.socketPosition));
            auto axis = measured.place(parts.capsule, {0.f, 0.f, 1.f})
                        - measured.place(parts.capsule);
            check(isNear(axis, parts.capsuleAxis));
            auto way = measured.place(parts.socket, {0.f, -1.f, 0.f})
                       - measured.place(parts.socket);
            check(isNear(way, parts.socketDirection));
        }
};

auto boomReaches = test("VocalProps/boomReachesAnyPoint") = []
{
    for (auto tip: {Vec3 {0.f, 1.5f, 0.2f}, Vec3 {-0.4f, 1.2f, -0.3f}, Vec3 {0.7f, 1.9f, 1.4f}})
    {
        auto foot = Vec3 {0.5f, 0.f, 0.8f};
        auto parts = BoomStandParts {};
        auto measured =
            Measured {[&](StageBuilder& builder)
                      { parts = addBoomStand(builder, boomStandReaching(foot, 1.3f, tip)); }};
        check(isNear(measured.place(parts.tip), tip));
        check(isNear(foot + parts.tipPosition, tip));
        check(std::abs(measured.bounds.minimum.y) < 0.004f);
        check(measured.triangles < 150000);
    }
};

auto capsuleFacesMouth = test("VocalProps/capsuleIsInFrontOfTheMouth") = []
{
    auto mouth = Vec3 {0.3f, 1.55f, -0.2f};
    auto facing = normalize(Vec3 {0.3f, -0.2f, 1.f});

    for (auto kind: {MicrophoneKind::Silver, MicrophoneKind::Dark, MicrophoneKind::Pencil})
        for (auto roll: {0.f, 90.f, 180.f})
        {
            auto parts = VocalMicrophoneParts {};
            auto measured = Measured {[&](StageBuilder& builder)
                                      {
                                          parts = addVocalMicrophone(
                                              builder,
                                              {.microphone = kind,
                                               .grille = Grille::Textured,
                                               .mouth = mouth,
                                               .facing = facing,
                                               .distance = 0.12f,
                                               .roll = roll,
                                               .popFilterDistance = 0.06f});
                                      }};

            auto away = parts.microphone.capsuleDepth + 0.12f;
            check(isNear(parts.capsulePosition, mouth + facing * away));
            check(isNear(measured.place(parts.microphone.capsule), parts.capsulePosition));
            check(isNear(parts.capsuleAxis, -facing));
            check(isNear(measured.place(parts.stand.tip), measured.place(parts.microphone.root)));
            check(isNear(measured.place(parts.popFilter.ring), mouth + facing * 0.06f));
            check(measured.bounds.minimum.y > -0.005f);
        }
};

auto standsAndCables = test("VocalProps/wholeSetUpIsUnderBudget") = []
{
    for (auto support: {MicrophoneSupport::Boom, MicrophoneSupport::Ceiling})
    {
        auto parts = VocalMicrophoneParts {};
        auto measured =
            Measured {[&](StageBuilder& builder)
                      { parts = addVocalMicrophone(builder, {.support = support}); }};
        report("silver, stand, filter and cable", measured);
        check(measured.triangles < 300000);
        check(parts.cable.isValid());
        check(parts.popFilter.ring.isValid());
        check(parts.hanger.root.isValid() == (support == MicrophoneSupport::Ceiling));
    }
};

auto musicStand = test("VocalProps/musicStandHoldsATablet") = []
{
    auto stand = MusicStandParts {};
    auto measured = Measured {[&](StageBuilder& builder)
                              { stand = addMusicStand(builder, {.height = 1.f, .lean = 20.f}); }};
    report("music stand", measured);
    check(measured.triangles < 150000);
    check(std::abs(measured.place(stand.rest).y - 1.f) < 0.03f);
    check(std::abs(measured.bounds.minimum.y) < 0.004f);
    check(measured.bounds.maximum.y > 1.25f && measured.bounds.maximum.y < 1.36f);
};

auto tablets = test("VocalProps/tabletsAreTheirSize") = []
{
    for (auto art: {TabletArt::Ember, TabletArt::Crouch})
    {
        auto parts = TabletParts {};
        auto measured = Measured {[&](StageBuilder& builder)
                                  { parts = addTablet(builder, {.art = art}); }};
        report("tablet", measured);
        auto size = measured.bounds.maximum - measured.bounds.minimum;
        check(isNear(size, parts.size, 0.006f));
        check((size.y > size.x) == isPortrait(art));
        check(std::abs(measured.bounds.minimum.y) < 0.003f);
        check(measured.triangles < 40000);

        for (auto grip: {parts.gripLeft, parts.gripRight, parts.gripBottom, parts.screen})
            check(grip.isValid());

        check(measured.place(parts.gripLeft, {1.f, 0.f, 0.f}).x < -0.5f);
        check(measured.place(parts.gripBottom, {1.f, 0.f, 0.f}).y < -0.5f);
    }
};

auto wallPieces = test("VocalProps/wallPiecesTakeASize") = []
{
    auto banner = Measured {[](StageBuilder& builder)
                            { addBanner(builder, {.size = {0.8f, 0.6f}}); }};
    report("banner", banner);
    check(std::abs(banner.bounds.maximum.x - 0.4f) < 0.004f);
    check(std::abs(banner.bounds.minimum.y + 0.3f) < 0.004f);
    check(banner.bounds.minimum.z > -0.001f && banner.bounds.maximum.z < 0.05f);
    check(banner.triangles < 150000);

    auto picture = Measured {[](StageBuilder& builder)
                             { addFramedSkyline(builder, {.size = {0.5f, 0.4f}}); }};
    report("picture", picture);
    check(std::abs(picture.bounds.maximum.x - 0.25f) < 0.002f);
    check(std::abs(picture.bounds.maximum.y - 0.2f) < 0.002f);
    check(picture.bounds.minimum.z > -0.001f && picture.bounds.maximum.z < 0.024f);
};

auto pictures = test("VocalProps/picturesArePainted") = []
{
    const auto* folder = std::getenv("AVENGER3D_CANVAS_DUMP");
    auto number = 0;

    auto look = [&](const Canvas& canvas)
    {
        auto middle = canvas.getPixel(canvas.getPixelWidth() / 2, canvas.getPixelHeight() / 2);
        auto corner = canvas.getPixel(5, 5);
        check(middle.a > 0.99f && corner.a > 0.99f);
        check(!(middle == corner));

        if (folder != nullptr)
            savePng(canvas,
                    std::string {folder} + "/vocal-" + std::to_string(number++) + ".png");
    };

    for (auto art: {TabletArt::Ember,
                    TabletArt::Crouch,
                    TabletArt::Sky,
                    TabletArt::Wing,
                    TabletArt::Mist})
        look(drawTabletArt(art));

    look(drawBanner());
    look(drawSkyline());
};
