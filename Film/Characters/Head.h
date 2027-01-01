#pragma once

#include "Film/Core/Stage.h"

#include <EACPModels/Model/Mesh.h>

#include <memory>
#include <string>

// A head with a face that moves. Styles are in HeadStyles.h, expressions in
// FacePose.h, the film's people in CastHeads.h.
//
// Origin and axes: the centre of the neck's top, which is hidden inside the
// head; +Y up along the neck, the face towards +Z, the head's own left at +X.
// The chin's underside is at y = -0.045, the crown at 0.185, the eyes at 0.068;
// the ears are 0.085 to either side, the nose tip at z = 0.115. A plug below
// the origin reaches down to -0.07 inside the neck, so the neck should be a
// round 0.050 to 0.060 in radius, up to y = 0 or a little above. Its front must
// stay behind z = 0.064, where the open mouth ends. Turn the root for nods and
// shakes.
namespace Avenger::Characters
{
using EACPModels::Primitive;
using EACPModels::Vector;

enum class HairStyle
{
    Bald,

    // Shorn: only shadow and stubble on the scalp.
    Shaved,

    // A few millimetres, with a sharp hairline.
    Buzz,

    // Thick and straight, combed forward, longer on top.
    ShortThick,

    // Short sides, the top brushed over to one side.
    ShortSide,

    // A huge round mass of ringlets down to the jaw.
    BigCurls,

    // Straight to the ears, with a heavy fringe swept towards the right.
    SideFringe,

    // Medium, full and wavy, tossed back off the forehead, down to the nape.
    Shaggy
};

enum class FacialHair
{
    None,
    Stubble,
    HeavyStubble,
    ShortBeard,
    FullBeard,

    // 15 cm, pointed, with hardly any moustache.
    LongGoatee
};

enum class GlassesStyle
{
    None,
    ThinRectangular,
    ThinRound,
    BlackFrame,

    // The singer's: fine dark metal with black temples, close to the face, and
    // coated lenses that show the lamps.
    FineMetal,

    // Dark wraparound sunglasses.
    Wraparound
};

enum class HeadphoneStyle
{
    None,

    // Black, twin wire headband over a strap, a wide brushed ring on each cup.
    SilverRing,

    // The same in black all over.
    AllBlack
};

enum class HeadphoneWear
{
    OnEars,

    // The right cup pushed back behind the ear.
    OneEarOff,
    RoundNeck
};

enum class HeadphoneCable
{
    None,
    LeftCup,

    // From the right cup, its last 15 cm bare white, yellow and orange wires.
    RightCupBareWires
};

// What is put on and taken off.
struct HeadAccessories
{
    GlassesStyle glasses = GlassesStyle::None;
    HeadphoneStyle headphones = HeadphoneStyle::None;
    HeadphoneWear headphoneWear = HeadphoneWear::OnEars;
    HeadphoneCable headphoneCable = HeadphoneCable::None;

    // A cable wound round the head and looped round the neck.
    bool cableRoundHead = false;
};

// Factors of an average head, 1 being that, unless they say otherwise.
struct HeadShape
{
    float width = 1.f;
    float jaw = 1.f;
    float chin = 1.f;
    float forehead = 1.f;

    // 0 is gaunt, 1 is round.
    float cheeks = 0.45f;

    // 0 is a clean jaw line, 1 a soft double chin.
    float underChin = 0.2f;

    float noseLength = 1.f;
    float noseWidth = 1.f;

    // 0 is straight, 1 has a bump on the bridge.
    float noseBump = 0.2f;

    float ears = 1.f;
    float lips = 1.f;
    float mouthWidth = 1.f;
    float eyes = 1.f;
    float browRidge = 1.f;

    // 0 is an even egg behind, 1 a skull that stands out above the nape.
    float occiput = 0.f;

    // The rest go from 0, the average, to 1.

    // A full, round face: jowls and cheeks filled out, no folds beside the
    // mouth, the chin short.
    float softness = 0.f;

    // A broad nose: a round tip between full wings, over open nostrils.
    float noseSoftness = 0.f;

    // The folds from the nose past the mouth, and the cheeks beside them, as
    // the mouth moves.
    float folds = 0.f;

    // The upper lip goes up and back off the teeth as the mouth opens, and the
    // lower one stays over its own.
    float upperTeeth = 0.f;

    // The corners stay up and apart when the jaw goes down: no round hole.
    float openCorners = 0.f;

    // One side of the nose and mouth a little higher than the other.
    float crooked = 0.f;

    // The lids rest lower on the iris.
    float heavyLids = 0.f;

    // Straight brows, close above the eyes, instead of arched ones.
    float lowBrows = 0.f;

    // A factor: from the front, a deep one looks like a gap between two teeth.
    float tongueGroove = 1.f;

    // Factors for a nose with noseSoftness: how far apart its wings are, how
    // wide the ball of the tip, how big the nostrils.
    float noseWings = 1.f;
    float noseTip = 1.f;
    float nostrils = 1.f;

    // Factors on top of `lips`, and the depth of the upper one's bow.
    float upperLip = 1.f;
    float lowerLip = 1.f;
    float lipBow = 1.f;

    // The singer's face modelled by hand (CageFace.h) instead of the one made
    // from these numbers, of which `eyes`, `forehead` and those of ears, hair
    // and brows still count. It has one form: his.
    bool sculpted = false;
};

struct HeadOptions
{
    std::string name = "Head";
    HeadShape shape;

    // Linear colours. Give the body's Materials::skin the same tone.
    Vec3 skinTone {0.46f, 0.26f, 0.165f};
    Vec3 eyeColour {0.055f, 0.025f, 0.011f};
    Vec3 hairColour {0.016f, 0.011f, 0.008f};
    Vec3 beardColour {0.016f, 0.011f, 0.008f};
    Vec3 browColour {0.016f, 0.011f, 0.008f};
    float skinShine = 0.4f;

    // The red of cheeks, nose and ears, and of light grazing the skin.
    float blush = 1.f;

    // 0 is none.
    float browWeight = 1.f;

    // Factors: the length of the lashes, how bright the whites of the eyes are,
    // and how much redder than the skin the lips.
    float lashes = 1.f;
    float eyeWhite = 1.f;

    // 0 to 1: eyes deep in their sockets, dark under the brows and beside the
    // nose, and more shade from the upper lids.
    float deepEyes = 0.f;

    // 0 to 1: how much of the skin shows between the hairs of the brows.
    float sparseBrows = 0.f;
    float lipRed = 1.f;

    // Lines round the eyes, mouth and forehead: 0 is 20 years old, 1 is 60.
    float age = 0.2f;

    HairStyle hair = HairStyle::ShortThick;
    FacialHair facialHair = FacialHair::None;
    GlassesStyle glasses = GlassesStyle::None;
    HeadphoneStyle headphones = HeadphoneStyle::None;
    HeadphoneWear headphoneWear = HeadphoneWear::OnEars;
    HeadphoneCable headphoneCable = HeadphoneCable::None;

    bool cheekMoles = false;
    bool earStud = false;

    // With addFigure: a strong neck modelled for views from behind, see Nape.h.
    bool strongNeck = false;

    // A cable wound round the head and looped round the neck.
    bool cableRoundHead = false;

    // More sets of things to wear instead of those above, numbered from 1:
    // showAccessories() picks one.
    Vector<HeadAccessories> moreAccessories;

    // What headphones round the neck hang from: a node placed as the head is
    // when it is held straight. None hangs them from the head, which then takes
    // them along when it nods.
    NodeHandle collar;

    // A plain neck and shoulders, for looking at a head alone: leave it out
    // where there is a body.
    bool bust = false;
};

// The face's moving parts. Pose them with applyFacePose (FacePose.h).
struct HeadParts
{
    NodeHandle root;

    // Follows the mouth: the lower half of the face with the back of the head,
    // and whatever grows on it.
    Vector<NodeHandle> lowerFace;

    // Follow the lids and brows, by side: 0 is the head's left (+X).
    Vector<NodeHandle> upperFace[2];

    NodeHandle eyes[2];

    // The lower teeth and tongue, on the jaw's hinge.
    NodeHandle jaw;

    // How far that turns at FacePose::jawOpen = 1.
    float jawDegrees = 0.f;

    // The lower face then has the targets of a sculpted one, see targetShapes().
    bool isSculpted = false;

    // Invalid where there are none; those of the first accessories.
    NodeHandle glasses;
    NodeHandle headphones;
    NodeHandle cups[2];
    NodeHandle bust;

    // Where a microphone goes and where a headphone cable starts, both empty
    // nodes on the root.
    NodeHandle mouthAnchor;
    NodeHandle cableAnchor;

    // By number, the first being HeadOptions' own.
    struct Worn
    {
        NodeHandle glasses, headphones, cable, cableAnchor;
        NodeHandle cups[2];
        bool coversEars = false;
    };

    Vector<Worn> accessories;
    NodeHandle ears[2];

    // Pressed flat by headphones, and free.
    TRS pressedEars[2], freeEars[2];

    int triangles = 0;
};

HeadAccessories accessoriesOf(const HeadOptions& options);

// These things on the head and no others. As built they are all there at once.
void showAccessories(StagePose& pose, const HeadParts& head, int index);

HeadParts addHead(StageBuilder& builder,
                  const HeadOptions& options = {},
                  const TRS& placement = {},
                  NodeHandle parent = {});

// ---------------------------------------------------------------------------
// What the styles are made on: the skin as a function.

// What the skin can do, each 0 to 1. Every one becomes a morph target.
struct FaceShape
{
    float jaw = 0.f;
    float wide = 0.f;
    float round = 0.f;
    float smile = 0.f;
    float raise = 0.f;
    float drop = 0.f;
    float browUp = 0.f;
    float browDown = 0.f;
    float blink = 0.f;
    float strain = 0.f;

    // Both rows of teeth, the jaw all but shut: a sculpted face only.
    float bared = 0.f;

    // Lips apart without the jaw: only in the shape that traced light sees.
    float part = 0.f;

    bool operator==(const FaceShape&) const = default;
};

// A place on the skin: degrees around from the front towards +X, and a height,
// which is y but for the jaw line's rise towards the ears, and for the dome
// above 0.105 (see HeadSurface::domeHeight).
struct SkinSpot
{
    float azimuth = 0.f;
    float height = 0.f;

    // 0 to 1 from the jaw line to the neck, 1 to 2 down the plug.
    float under = 0.f;

    // Which lip or lid the line between two belongs to.
    bool isUpper = true;
};

class CageSurface;

class HeadSurface
{
public:
    explicit HeadSurface(const HeadShape& shapeToUse, float ageToUse = 0.2f);

    Vec3 point(const SkinSpot& spot, const FaceShape& face = {}) const;
    Vec3 normal(const SkinSpot& spot) const;

    // By x instead of the angle, on the front of the face.
    SkinSpot spotAt(float x, float height) const;

    // The spot's height at `degrees` up the dome, 90 being the crown.
    float domeHeight(float degrees) const;

    // Moves a point out of the head, to `clearance` above the bare skin, or
    // back to `farthest` from it where that is given.
    Vec3 pushedOut(const Vec3& point, float clearance, float farthest = 0.f) const;

    Vec3 eyeCentre(int side) const;
    float eyeRadius() const;

    // From the lips' line to their edge, negative for the lower lip.
    float lipHeight(float x, bool isUpper) const;
    float mouthHalfWidth() const;

    const HeadShape& getShape() const { return shape; }

    // None unless the shape is sculpted. It then answers point, normal and what
    // is asked about the mouth, for the same spots.
    const CageSurface* getCage() const { return cage.get(); }

    static constexpr auto domeStart = 0.105f;
    static constexpr auto jawLine = -0.045f;
    static constexpr auto mouthLine = -0.004f;
    static constexpr auto eyeLine = 0.067f;
    static constexpr auto faceSplit = 0.047f;
    static constexpr auto jawDegrees = 23.f;
    static Vec3 jawHinge() { return {0.f, -0.004f, -0.004f}; }

private:
    struct Section
    {
        float width, front, back;
    };

    Section sectionAt(float height) const;
    Vec3 pushedOffEgg(const Vec3& point, float clearance, float farthest) const;
    float frontDepth(float x, float height) const;
    Vec3 lofted(const SkinSpot& spot) const;
    float sculpted(float x, float height, bool isUpper, const FaceShape& face) const;
    float fullness(float x, float height) const;
    float noseDepth(float x, float height) const;
    Vec3 broadNose(float x, float height) const;

    HeadShape shape;
    float age = 0.2f;
    std::shared_ptr<const CageSurface> cage;
};

// Triangles that grow from one spot and move with it.
struct Rooted
{
    Primitive mesh;
    SkinSpot root;
};

enum class FaceRegion
{
    Lower,
    Upper
};

// One mesh with the region's morph targets, in the order applyFacePose sets.
Primitive joinedOnFace(const HeadSurface& surface,
                       const Vector<Rooted>& pieces,
                       FaceRegion region);

// The region's targets as shapes; the first is what is always on, for the skin
// is built a little smaller than it is drawn (see characters-heads.md). Below, a
// sculpted face has bared teeth instead of strain, which is wide and smile there.
Vector<FaceShape> targetShapes(FaceRegion region, bool isSculpted = false);

// Adds a mesh that has the targets, the first of them on.
NodeHandle addOnFace(StageBuilder& builder,
                     const std::string& name,
                     Primitive mesh,
                     MaterialHandle material,
                     NodeHandle parent);

// The skin's painted colour round there, without its finest dots, as a share of
// the skin tone.
Vec3 skinPaintNear(const HeadSurface& surface,
                   const HeadOptions& options,
                   const SkinSpot& spot);

// 1 at 0, a third at `width`, soon nothing beyond.
float bell(float distance, float width);
} // namespace Avenger::Characters
