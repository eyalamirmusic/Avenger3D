#pragma once

#include "Film/Takes/Vocalist/WindowShot.h"

// What the singer's low and side views share: a lens put where a point of the
// room is at its measured place in the frame, and him in any outfit, laid out as
// in WindowShot.h by pixels of a 960x540 copy of the native picture.
namespace Avenger::FittedShot
{
using WindowShot::Lens;

// This lens, moved until `point` is seen at that pixel, that deep.
inline Lens lensSeeing(Lens lens, const Vec3& point, const Vec2& pixel, float depth)
{
    lens.eye = {};
    lens.eye = point - lens.pixel(pixel.x, pixel.y, depth);
    return lens;
}

struct SingerPlan
{
    Vec3 mouth;

    // Degrees that he is turned from the lens to the picture's right.
    float turn = 0.f;
    float lean = 4.f;
    float chinUp = 0.f;
    std::string_view outfit = "green-check";
};

inline PlacedSinger
    placeSinger(StagePose& pose, const LiveRoomStage& room, const Lens& lens, const SingerPlan& plan)
{
    auto heading = lens.heading + 180.f + plan.turn;
    auto back = turnY(heading) * Vec3 {0.f, 0.f, -0.1f};
    return standSinger(pose,
                       room,
                       {.spot = {.feet = {plan.mouth.x + back.x, 0.f, plan.mouth.z + back.z},
                                 .headingDegrees = heading},
                        .outfit = plan.outfit,
                        .lean = plan.lean,
                        .chinUp = plan.chinUp,
                        .mouth = plan.mouth});
}

// The light in his face, coming from there as the picture has it: to the right,
// up, and towards the lens.
inline void lightFrom(StagePose& pose,
                      const LiveRoomStage& room,
                      const Lens& lens,
                      const Vec3& mouth,
                      const Vec3& from,
                      float strength)
{
    auto way = lens.right() * from.x + lens.up() * from.y - lens.forward() * from.z;
    lightSinger(pose, room, mouth, normalize(way), strength);
    pose.setLightColour(room.singerLight, {0.92f, 0.97f, 1.f});
}

// The same from exactly there, not from above him: for a lens that sees his face
// from below. Aimed a little over his mouth, to be weaker on the shirt.
inline void lightFromLow(StagePose& pose,
                         const LiveRoomStage& room,
                         const Lens& lens,
                         const Vec3& mouth,
                         const Vec3& from,
                         float strength)
{
    auto way = lens.right() * from.x + lens.up() * from.y - lens.forward() * from.z;
    lightSinger(pose, room, mouth, normalize(way), strength);
    auto place = mouth + normalize(way) * 0.9f;
    pose.place(room.singerLight, at(place, aimAt(place, mouth + Vec3 {0.f, 0.1f, 0.f})));
    pose.setLightColour(room.singerLight, {1.f, 0.82f, 0.64f});
}

// Of the two from below, with the window behind him.
inline Look lowLook(float exposure)
{
    auto look = liveRoomLook(LiveRoomUse::VocalBacklit);
    look.exposure = exposure;
    look.environmentIntensity *= 2.5f;
    look.grade.contrast = 1.08f;
    look.grade.saturation = 0.54f;
    look.grade.tint = {0.95f, 1.f, 1.06f};
    look.grade.lift = {0.035f, 0.035f, 0.045f};
    return look;
}

// `around` scales the light that is everywhere in the room.
inline Look look(LiveRoomUse use, float exposure, float around = 1.f)
{
    auto look = liveRoomLook(use);
    look.exposure = exposure;
    look.environmentIntensity *= around;
    look.grade.contrast = 1.12f;
    look.grade.saturation = 0.8f;
    look.grade.tint = {0.97f, 1.f, 1.02f};
    return look;
}
} // namespace Avenger::FittedShot
