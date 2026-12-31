#pragma once

#include "Film/Characters/Figure.h"
#include "Film/Core/Look.h"
#include "Film/Core/Stage.h"
#include "Film/Props/Amp.h"
#include "Film/Props/DrumKit.h"
#include "Film/Props/Guitars.h"
#include "Film/Props/MicStands.h"
#include "Film/Props/Tablets.h"
#include "Film/Sets/LiveRoom.h"

#include <array>

// The foam-lined live room with everything that was ever in it, as one stage:
// the drummer's, the singer's and the sunburst guitar's takes. Coordinates are
// those of Film/Sets/LiveRoom.h: x 3.75 (window wall) to 6.95, z -5.2 (socket
// wall) to -1.4 (cupboards), y up from the floor.
//
// A take's blocking says what it is for, then adds what it needs:
//
//   const auto& room = liveRoomStage();
//   useLiveRoom(pose, room, LiveRoomUse::Vocal);
//   placeMicrophone(pose, room.microphones.silverSlung,
//                   {.mouth = mouth, .facing = towardsMicrophone});
//
// and its Look starts from liveRoomLook(use). LiveRoomCast.h adds the people:
//
//   auto singer = standSinger(pose, room, {.spot = room.positions.vocalWindow});
//   bringMicrophone(pose, room, room.microphones.silverSlung, singer);
namespace Avenger
{
inline constexpr auto liveRoomStageId = "live-room";

// Which setups each use is for. The amber, masked, spotlit and bleached looks of
// the singer are effects on the panel, not lights.
//
// Drums: all of drummer/*. The kit on its mat, the amplifier and the yellow tag;
//   one warm lamp, the room falling to black. The rolled-up carpet is hidden:
//   drummer/cymbal-tap-blue-shirt shows room.dressing.carpetRoll.
// Guitar: guitarist/standing-front-full, both seated sunburst setups and those by
//   the window. The amplifier with its microphone, and the gig bag.
// Vocal: vocalist/* but for those below. The folding chair and the black bag;
//   microphones, music stand and tablets are placed by each take.
// VocalBacklit: vocalist/low-front-navy-close and low-front-navy-wide, and a
//   start for profile-left-low. As Vocal, lit coldly from over the window.
using LiveRoomUse = Sets::LiveRoomUse;

// A microphone with its boom stand, cable and pop filter. Hidden until
// placeMicrophone(). In the root's space the lips are at (0, 1.45, 0) and the
// singer faces +Z, his left at +X.
struct MicrophoneRig
{
    NodeHandle root;
    Props::VocalMicrophoneParts parts;
};

// Sides are the singer's own; in a picture taken from in front of him his left
// is on the right.
struct LiveRoomMicrophones
{
    // Large silver. Slung: head down and to his right, from a stand at his left
    // (front-window, low-front-navy-*, face-from-right-window).
    MicrophoneRig silverSlung;

    // Standing upright (profile-right-banner, front-banner-gaze-right,
    // face-from-right-cupboard-banner, face-leaning-mic-left-red).
    MicrophoneRig silverUpright;

    // Upside down from a high boom (face-low-tablet-warrior,
    // canted-upturned-tablet-sky, profile-left-ear-cup-navy). Cheap grille.
    MicrophoneRig silverHanging;

    // Lying level with its end towards him (bust-from-right-canted,
    // face-from-left-foam). Cheap grille.
    MicrophoneRig silverEndOn;

    // Dark, square. Upright (the green shirt's profile and tablet setups,
    // full-body-high, and the red shirt's but for those below).
    MicrophoneRig darkUpright;

    // Leaning to his left, from a stand at his right (front-music-stand,
    // face-three-quarter-left-spotlit, front-over-mic-red, canted-narrow-red).
    MicrophoneRig darkTilted;

    // Lying across (canted-close-red, mouth-ecu-front-red).
    MicrophoneRig darkLevel;

    // Slim, sung into at its end (front-slim-mic-left, front-slim-mic-right).
    MicrophoneRig pencil;
};

struct MicrophoneSpot
{
    // The middle of the lips, in the stage's space.
    Vec3 mouth;

    // From the lips to the microphone, of any length: the way he faces, or to
    // one side of it where the microphone is not straight in front.
    Vec3 facing {0.f, 0.f, 1.f};

    // From the lips to the outside of the grille.
    float distance = 0.14f;

    // From the grille back to the pop filter's gauze.
    float filterGap = 0.07f;
};

// Shows the rig with its capsule there, its foot on the floor. Good for mouths
// 1.3 to 1.75 high and directions up to 25 degrees off level.
void placeMicrophone(StagePose& pose,
                     const MicrophoneRig& rig,
                     const MicrophoneSpot& spot);

struct HeldProps
{
    // Hidden until a take shows them. Place the group; the prop's own origin,
    // its grip, is at the group's.
    NodeHandle guitarHold;
    Props::GuitarParts guitar;
    NodeHandle strap;
    NodeHandle pick;

    NodeHandle rightStickHold, leftStickHold;
    Props::DrumStickPair sticks;
};

// Where someone stands: feet on the floor, turned about +Y from facing +Z, and
// roughly his lips: the singer's own are at 1.52 (LiveRoomCast.h has them).
struct LiveRoomSpot
{
    Vec3 feet;
    float headingDegrees = 0.f;
    Vec3 mouth;

    Vec3 facing() const;
};

struct LiveRoomPositions
{
    // The bible's zones for the singer. windowNorth is by the ribbed panel, with
    // the window's edge at his right: front-music-stand.
    LiveRoomSpot vocalWindow, vocalWindowNorth, vocalDoor, vocalBanner, vocalFoam,
        vocalCorner;
    LiveRoomSpot guitarByAmp, guitarByWindow;

    // Under the drummer's seat, facing his kit.
    LiveRoomSpot drummer;
};

// Under the ball of the drummer's foot, in the stage.
struct LiveRoomPedal
{
    // 0 is up, 1 pressed.
    Characters::FootPlace at(float press) const;

    Characters::FootPlace up, down;
};

struct LiveRoomPedals
{
    LiveRoomPedal rightKick, leftKick, hiHat;
};

// Each once, with all outfits, and hidden: LiveRoomCast.h puts them at their
// places in one call each.
struct LiveRoomPerformers
{
    Characters::FigureParts drummer, singer, guitarist;
    LiveRoomPedals pedals;
};

struct LiveRoomStage
{
    const Props::TabletParts& operator[](Props::TabletArt art) const
    {
        return tablets[static_cast<std::size_t>(art)];
    }

    Sets::LiveRoomParts room;
    LiveRoomPerformers performers;

    // The kit with the cables around it; drumKit.root moves the kit alone.
    NodeHandle drums;
    Props::DrumKitParts drumKit;

    // The amplifier with its microphone and cables.
    NodeHandle amplifierCorner;
    Props::AmpParts amplifier;
    NodeHandle amplifierMicrophone;

    LiveRoomMicrophones microphones;

    // With the Mist tablet on it, which hides and shows with the stand. The desk
    // faces the stand's +Z. Hidden until a take shows it.
    Props::MusicStandParts musicStand;

    // By TabletArt. All but Mist are on their own, hidden until a take shows them.
    std::array<Props::TabletParts, 5> tablets;

    HeldProps held;

    NodeHandle banner;
    NodeHandle picture;

    // A soft light in the singer's face, in none of the sets and off until
    // lightSinger().
    NodeHandle singerLight;

    LiveRoomPositions positions;
};

// Builds the stage if need be. Not for the stage's own build().
const LiveRoomStage& liveRoomStage();

// One light set on and the others off, the dressing to match, and the kit and the
// amplifier there or not. Leaves people and what is placed alone.
void useLiveRoom(StagePose& pose, const LiveRoomStage& stage, LiveRoomUse use);

// The Look to start from: how dark the room is around the lights.
Look liveRoomLook(LiveRoomUse use);

// Switches the singer's light on in front of and above this mouth.
void lightSinger(StagePose& pose,
                 const LiveRoomStage& stage,
                 const Vec3& mouth,
                 const Vec3& facing,
                 float strength = 1.f);

// Shows a tablet pressed to the far side of the window's glass, its middle this
// far along (north, metres) and up from the windowHand anchor.
void placeTabletAtWindow(StagePose& pose,
                         const LiveRoomStage& stage,
                         Props::TabletArt art,
                         float along = 0.f,
                         float up = 0.f);

// Where the drum kit's own space is in the stage: its origin under the seat, the
// drummer facing +Z.
TRS drumKitPlace();

// A point of that space in the stage's.
Vec3 fromDrumKit(const Vec3& point);
} // namespace Avenger
