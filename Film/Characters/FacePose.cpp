#include "Film/Characters/FacePose.h"

#include "Film/Characters/CageShapes.h"
#include "Film/Characters/CageSurface.h"
#include "Film/Kit/Materials/FloatImage.h"
#include "Film/Kit/Shapes/MeshOps.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace Avenger::Characters
{
namespace
{
constexpr auto radians = std::numbers::pi_v<float> / 180.f;

float sideOf(float x)
{
    return x < 0.f ? -1.f : 1.f;
}

float smoothMax(float a, float b, float softness)
{
    auto h = std::clamp(0.5f + 0.5f * (a - b) / softness, 0.f, 1.f);
    return b + (a - b) * h + softness * h * (1.f - h);
}

// A curve through points given in rising order, level at both ends.
template <int count>
float curveAt(const float (&xs)[count], const float (&ys)[count], float x)
{
    if (x <= xs[0])
        return ys[0];

    if (x >= xs[count - 1])
        return ys[count - 1];

    auto i = 0;

    while (x > xs[i + 1])
        ++i;

    auto slope = [&](int k)
    {
        if (k == 0 || k == count - 1)
            return 0.f;

        return (ys[k + 1] - ys[k - 1]) / (xs[k + 1] - xs[k - 1]);
    };

    auto width = xs[i + 1] - xs[i];
    auto t = (x - xs[i]) / width;
    auto t2 = t * t;
    auto t3 = t2 * t;
    return (2.f * t3 - 3.f * t2 + 1.f) * ys[i] + (t3 - 2.f * t2 + t) * width * slope(i)
           + (3.f * t2 - 2.f * t3) * ys[i + 1] + (t3 - t2) * width * slope(i + 1);
}

// The quarter of a rounded outline that reaches `x` at `width` and `depth` in
// the middle, 0 to 1 of the depth.
float roundedShare(float x, float width, float power)
{
    auto share = std::min(std::abs(x) / width, 0.985f);
    return std::pow(1.f - std::pow(share, power), 1.f / power);
}

constexpr auto frontPower = 2.35f;
constexpr auto backPower = 2.15f;

struct Opening
{
    // Where the lid's edge is, from the eyes' line.
    float edge = 0.f;
};

constexpr auto eyeX = 0.0318f;
constexpr auto fissure = 0.0142f;
constexpr auto upperLid = 0.0118f;
constexpr auto lowerLid = 0.0108f;

float lidEdge(float outwards, bool isUpper, float blink, float scale, float heavy)
{
    auto e = outwards / (fissure * scale);

    if (std::abs(e) >= 1.f)
        return 0.f;

    auto arch = std::pow(1.f - e * e, 0.62f);
    auto open = isUpper ? 0.0060f * arch * (1.f - 0.14f * e)
                        : -0.0043f * arch * (1.f + 0.2f * e);
    open *= 1.f - (isUpper ? 0.28f : 0.10f) * heavy;
    return scale * (open * (1.f - blink) - 0.0018f * arch * blink);
}
} // namespace

float bell(float distance, float width)
{
    auto share = distance / width;
    return std::exp(-share * share);
}

HeadSurface::HeadSurface(const HeadShape& shapeToUse, float ageToUse)
    : shape(shapeToUse)
    , age(ageToUse)
{
    // Until it is there, this is the head without one that it is measured by.
    if (shape.sculpted)
        cage = std::make_shared<const CageSurface>(*this);
}

HeadSurface::Section HeadSurface::sectionAt(float height) const
{
    static constexpr float heights[] = {
        -0.045f, -0.034f, -0.018f, -0.004f, 0.015f, 0.045f, 0.068f, 0.085f, 0.105f};
    static constexpr float widths[] = {
        0.0490f, 0.0560f, 0.0620f, 0.0662f, 0.0702f, 0.0738f, 0.0745f, 0.0752f, 0.0765f};
    static constexpr float fronts[] = {
        0.0780f, 0.0855f, 0.0868f, 0.0872f, 0.0875f, 0.0870f, 0.0862f, 0.0880f, 0.0890f};
    static constexpr float backs[] = {
        0.0520f, 0.0545f, 0.0610f, 0.0700f, 0.0810f, 0.0930f, 0.0980f, 0.1000f, 0.1005f};

    auto result = Section {curveAt(heights, widths, height),
                           curveAt(heights, fronts, height),
                           curveAt(heights, backs, height)};

    auto low = smoothStep(0.03f, -0.02f, height);
    auto fat = (shape.cheeks - 0.45f) * bell(height - 0.008f, 0.040f);
    result.width *= shape.width * (1.f + (shape.jaw - 1.f) * low + 0.07f * fat);
    result.width += 0.0018f * shape.softness * bell(height - 0.012f, 0.034f);
    result.front += 0.014f * (shape.chin - 1.f) * smoothStep(-0.015f, -0.035f, height);
    result.back += shape.occiput
                   * (0.0085f * bell(height - 0.092f, 0.040f) - 0.0035f * bell(height - 0.012f, 0.022f));
    return result;
}

float HeadSurface::domeHeight(float degrees) const
{
    return domeStart + 0.08f * shape.forehead * std::sin(degrees * radians);
}

float HeadSurface::frontDepth(float x, float height) const
{
    auto section = sectionAt(std::min(height, domeStart));
    auto scale = 1.f;

    if (height > domeStart)
    {
        auto up = std::min((height - domeStart) / (0.08f * shape.forehead), 0.999f);
        scale = std::pow(1.f - up * up, 0.48f);
    }

    return scale * section.front
           * roundedShare(x, scale * section.width, frontPower);
}

Vec3 HeadSurface::lofted(const SkinSpot& spot) const
{
    auto turn = std::abs(spot.azimuth);
    auto section = sectionAt(std::min(spot.height, domeStart));
    auto scale = 1.f;

    if (spot.height > domeStart)
    {
        auto up = std::min((spot.height - domeStart) / (0.08f * shape.forehead), 1.f);
        scale = std::pow(std::max(0.f, 1.f - up * up), 0.48f);
    }

    auto across = std::sin(spot.azimuth * radians);
    auto along = std::cos(spot.azimuth * radians);
    auto power = along >= 0.f ? frontPower : backPower;
    auto depth = along >= 0.f ? section.front : section.back;
    auto reach = std::pow(std::pow(std::abs(across) / section.width, power)
                              + std::pow(std::abs(along) / depth, power),
                          -1.f / power);

    auto rise = 0.040f * smoothStep(14.f, 96.f, turn)
                + 0.006f * smoothStep(100.f, 180.f, turn);
    auto low = smoothStep(0.034f, jawLine, spot.height);
    auto result = Vec3 {scale * reach * across,
                        spot.height + rise * low,
                        scale * reach * along};
    result.y += 0.0035f * shape.softness * smoothStep(-0.014f, jawLine, spot.height)
                * smoothStep(80.f, 20.f, turn);

    if (spot.under <= 0.f)
        return result;

    auto share = std::min(spot.under, 1.f);
    auto side = smoothStep(12.f, 85.f, turn);
    auto neck = Vec3 {0.045f * across,
                      -0.036f + (result.y - 0.022f + 0.036f) * side,
                      0.045f * along};
    auto point = lerp(result, neck, share);
    auto sag = 0.004f + 0.012f * shape.underChin;
    point.y -= sag * std::sin(std::numbers::pi_v<float> * share)
               * (1.f - 0.85f * side);

    // The plug gets narrower as it goes down, so that a head thrown back does
    // not swing it out through the throat.
    if (spot.under > 1.f)
    {
        auto down = spot.under - 1.f;
        point.y += (-0.07f - point.y) * down;
        point.x *= 1.f - 0.55f * down;
        point.z *= 1.f - 0.55f * down;
    }

    return point;
}

float HeadSurface::mouthHalfWidth() const
{
    return cage ? cage->mouthHalfWidth() : 0.0255f * shape.mouthWidth;
}

float HeadSurface::lipHeight(float x, bool isUpper) const
{
    if (cage)
        return cage->lipHeight(x, isUpper);

    auto u = x / mouthHalfWidth();

    if (std::abs(u) >= 1.f)
        return 0.f;

    if (!isUpper)
    {
        // What makes it fuller is in the middle, not round the corners.
        auto taper = 0.62f + 0.5f * (shape.lowerLip - 1.f);
        return -0.0108f * shape.lips * shape.lowerLip * std::pow(1.f - u * u, taper);
    }

    auto bow = 1.f
               + shape.lipBow
                     * (0.06f * bell(std::abs(x) - 0.0062f, 0.004f) - 0.2f * bell(x, 0.0034f));
    return 0.0083f * shape.lips * shape.upperLip * std::pow(1.f - u * u, 0.8f) * bow;
}

float HeadSurface::noseDepth(float x, float height) const
{
    static constexpr float heights[] = {0.0125f,
                                        0.0165f,
                                        0.0195f,
                                        0.0230f,
                                        0.0275f,
                                        0.0320f,
                                        0.0400f,
                                        0.0520f,
                                        0.0630f,
                                        0.0730f,
                                        0.0860f};
    static constexpr float depths[] = {0.f,
                                       0.0012f,
                                       0.0085f,
                                       0.0190f,
                                       0.0243f,
                                       0.0238f,
                                       0.0200f,
                                       0.0152f,
                                       0.0098f,
                                       0.0052f,
                                       0.0010f};
    static constexpr float widths[] = {0.0060f,
                                       0.0070f,
                                       0.0088f,
                                       0.0098f,
                                       0.0104f,
                                       0.0100f,
                                       0.0088f,
                                       0.0082f,
                                       0.0076f,
                                       0.0082f,
                                       0.0120f};

    // A longer nose hangs lower at the tip but keeps its root.
    auto stretched = 0.086f - (0.086f - height) / (0.7f + 0.3f * shape.noseLength);
    auto wide = 0.5f + 0.5f * shape.noseWidth;
    auto depth = curveAt(heights, depths, stretched) * shape.noseLength;
    depth += 0.0028f * shape.noseBump * bell(height - 0.053f, 0.0095f);

    auto width = curveAt(heights, widths, stretched) * wide;
    auto low = smoothStep(0.044f, 0.030f, stretched);
    auto u = std::abs(x) / width;
    auto ridge = depth * (1.f - 0.13f * low) * std::exp(-0.95f * std::pow(u, 2.1f));
    auto foot = 0.30f * depth * bell(x, 1.95f * width);

    // The tip is a ball of its own, and so is each wing.
    auto tx = x / (0.0105f * wide);
    auto ty = (stretched - 0.0278f) / 0.0088f;
    auto tip =
        0.0250f * shape.noseLength * std::exp(-std::pow(tx * tx + ty * ty, 1.25f));
    auto wx = (std::abs(x) - 0.0122f * shape.noseWidth) / (0.0070f * wide);
    auto wy = (stretched - 0.0232f) / 0.0076f;
    auto wing = 0.0138f * std::exp(-std::pow(wx * wx + wy * wy, 1.45f));
    auto result = smoothMax(smoothMax(ridge, tip, 0.0030f), foot + wing, 0.0040f) - 0.0017f;
    result = std::max(result, 0.f);

    auto nx = (std::abs(x) - 0.0070f * wide) / 0.0036f;
    auto ny = (stretched - 0.0188f) / 0.0022f;
    auto nostril = std::exp(-std::pow(nx * nx + ny * ny, 1.4f));
    return result - 0.0075f * nostril;
}

// The nose of noseSoftness, which also moves the skin along the face: up into
// the nostrils and out over the crease of the wings.
Vec3 HeadSurface::broadNose(float x, float height) const
{
    static constexpr float heights[] = {0.0130f,
                                        0.0160f,
                                        0.0200f,
                                        0.0240f,
                                        0.0290f,
                                        0.0350f,
                                        0.0430f,
                                        0.0520f,
                                        0.0630f,
                                        0.0730f,
                                        0.0860f};
    static constexpr float depths[] = {0.f,
                                       0.0025f,
                                       0.0090f,
                                       0.0160f,
                                       0.0188f,
                                       0.0194f,
                                       0.0176f,
                                       0.0144f,
                                       0.0092f,
                                       0.0050f,
                                       0.0010f};
    static constexpr float widths[] = {0.0060f,
                                       0.0058f,
                                       0.0062f,
                                       0.0100f,
                                       0.0146f,
                                       0.0146f,
                                       0.0126f,
                                       0.0108f,
                                       0.0092f,
                                       0.0088f,
                                       0.0120f};

    auto stretched = 0.086f - (0.086f - height) / (0.7f + 0.3f * shape.noseLength);
    auto wide = 0.5f + 0.5f * shape.noseWidth;
    auto side = sideOf(x);
    auto ax = std::abs(x);

    auto depth = curveAt(heights, depths, stretched) * shape.noseLength;
    depth += 0.0028f * shape.noseBump * bell(height - 0.053f, 0.0095f);
    auto width = curveAt(heights, widths, stretched) * wide;
    auto ridge = depth * std::exp(-0.8f * std::pow(ax / width, 2.1f));
    auto foot = 0.30f * depth * bell(x, 1.9f * width);

    // Its underside slopes up from the lip to the tip, so that the nostrils show
    // from the front.
    auto tx = x / (0.0166f * wide * shape.noseTip);
    auto ty = stretched - 0.0294f;
    ty /= ty < 0.f ? 0.0094f : 0.0120f * shape.noseTip;
    auto tip = 0.0212f * shape.noseLength * std::exp(-std::pow(tx * tx + ty * ty, 1.45f));

    auto wx = (ax - 0.0140f * wide * shape.noseWings) / (0.0066f * wide);
    auto wy = stretched - 0.0264f;
    wy /= wy < 0.f ? 0.0064f : 0.0080f;
    auto wing = std::exp(-std::pow(wx * wx + wy * wy, 1.5f));

    auto nx = (ax - 0.0074f * wide) / (0.0044f * shape.nostrils);
    auto ny = (stretched - 0.0196f) / (0.0032f * shape.nostrils);
    auto nostril = std::exp(-std::pow(nx * nx + ny * ny, 1.6f));

    auto out = smoothMax(smoothMax(ridge, tip, 0.0035f), foot + 0.0108f * wing, 0.0034f);

    return {side * 0.0012f * wing * smoothStep(-0.4f, 0.8f, wx),
            0.0035f * nostril,
            std::max(out - 0.0013f, 0.f) - 0.0070f * nostril};
}

float HeadSurface::sculpted(float x,
                            float height,
                            bool isUpper,
                            const FaceShape& face) const
{
    auto ax = std::abs(x);
    auto result = (1.f - shape.noseSoftness) * noseDepth(x, height);

    // Brow ridge, the dip between the brows, temples and eye sockets.
    result += 0.0042f * shape.browRidge * bell(height - 0.0855f, 0.0085f)
              * smoothStep(0.056f, 0.036f, ax) * (0.65f + 0.35f * smoothStep(0.f, 0.012f, ax));
    result -= 0.0050f * bell(ax - 0.0300f, 0.0160f) * bell(height - 0.0690f, 0.0105f);
    result -= 0.0028f * bell(ax - 0.0165f, 0.0050f) * bell(height - 0.0700f, 0.0080f);

    // Cheekbones, and the hollow under them.
    result += (0.0040f - 0.0020f * shape.softness) * bell(ax - 0.0460f, 0.0150f)
              * bell(height - 0.0480f, 0.0120f);
    result += 0.0022f * shape.softness * bell(ax - 0.0380f, 0.0200f)
              * bell(height + 0.0100f, 0.0220f);
    result += (0.0095f * shape.cheeks - 0.0030f) * bell(ax - 0.0400f, 0.0180f)
              * bell(height - 0.0180f, 0.0220f);

    // From the nose's wings past the mouth's corners.
    auto foldX = 0.0205f + 0.33f * (0.0240f - height);
    auto fold = bell(ax - foldX, 0.0034f + 0.0014f * shape.folds) * smoothStep(-0.014f, 0.002f, height)
                * smoothStep(0.031f, 0.021f, height);
    auto depth = (0.0010f + 0.0014f * age) * (1.f - 0.8f * shape.softness) + 0.0022f * face.smile + 0.0018f * face.raise
                 + 0.0020f * face.strain;
    auto pulled = shape.folds
                  * (0.1f + 0.7f * face.raise + 0.6f * face.wide + 0.35f * face.jaw
                     - 0.3f * face.round);
    result -= (depth + 0.0010f * pulled) * fold;
    result += 0.0016f * pulled * bell(ax - foldX - 0.0085f, 0.0065f)
              * smoothStep(-0.016f, 0.004f, height) * smoothStep(0.040f, 0.024f, height);

    // The mound of the teeth, the groove under the nose, the lips.
    auto d = height - mouthLine;
    auto half = mouthHalfWidth();
    result += 0.0056f * bell(x, 0.0270f) * bell(d - 0.003f, 0.0170f);
    auto groove = smoothStep(0.0060f, 0.0100f, d) * smoothStep(0.0195f, 0.0160f, d);
    result += groove * (1.f - 0.6f * shape.softness)
              * (0.0008f * bell(ax - 0.0044f, 0.0020f) - 0.0011f * bell(x, 0.0024f));

    auto lip = lipHeight(x, isUpper);

    if (std::abs(lip) > 1e-5f)
    {
        auto s = d / lip;
        auto p = std::sqrt(1.f - (x / half) * (x / half));
        auto full = (isUpper ? 0.0040f * shape.upperLip : 0.0050f * shape.lowerLip)
                    * (0.35f + 0.65f * shape.lips)
                    * (1.f - 0.25f * face.wide + 0.2f * face.round
                       - (isUpper ? 0.25f : 0.45f) * face.jaw);
        auto swell = s < 1.f ? std::pow(std::sin(std::numbers::pi_v<float>
                                                 * std::pow(std::max(s, 0.f), 0.72f)),
                                        0.75f)
                             : 0.f;
        result += full * std::pow(p, 0.6f) * swell;
        result += 0.0007f * p * bell(d - lip, 0.0014f);
        result -= 0.0012f * p * bell(d, 0.0013f);
    }

    // The mouth's corners tuck in.
    result -= 0.0024f * bell(ax - half - 0.0015f, 0.0045f) * bell(d, 0.0050f);

    // Under the lower lip, and the chin.
    result -= 0.0042f * (1.f - 0.65f * shape.softness) * bell(height + 0.0195f, 0.0055f)
              * bell(x, 0.0200f);
    result += 0.0070f * shape.chin * bell(x, 0.0165f) * bell(height + 0.0325f, 0.0110f);

    // Bags under the eyes, forehead lines.
    result -= 0.0010f * age * bell(ax - 0.0300f, 0.0120f) * bell(height - 0.0525f, 0.0022f);

    for (auto line: {0.103f, 0.112f, 0.121f})
        result -= (0.0005f * age + 0.0006f * face.browUp * smoothStep(0.f, 0.008f, ax))
                  * bell(height - line, 0.0016f)
                  * bell(x, 0.032f);

    result -= 0.0020f * face.browDown * bell(ax - 0.0050f, 0.0019f)
              * bell(height - 0.0830f, 0.0070f);

    // Strain: furrows between the brows and across the nose's root.
    result -= 0.0014f * face.strain * bell(ax - 0.0055f, 0.0024f)
              * bell(height - 0.0850f, 0.0085f);
    result -= 0.0008f * face.strain * bell(height - 0.0710f, 0.0018f) * bell(x, 0.0100f);
    return result;
}

float HeadSurface::fullness(float x, float height) const
{
    auto ax = std::abs(x);
    return 0.0035f * shape.cheeks * smoothStep(0.028f, 0.056f, ax)
           * bell(height - 0.004f, 0.026f);
}

Vec3 HeadSurface::eyeCentre(int side) const
{
    auto lid = eyeRadius() + 0.0011f;
    return {side == 0 ? eyeX : -eyeX,
            eyeLine + 0.0004f,
            frontDepth(eyeX, eyeLine) - 0.0030f - lid};
}

float HeadSurface::eyeRadius() const
{
    return 0.0142f * shape.eyes;
}

Vec3 HeadSurface::point(const SkinSpot& spot, const FaceShape& face) const
{
    if (cage)
        return cage->point(spot, face);

    auto place = lofted(spot);
    auto restX = place.x;
    auto turn = std::abs(spot.azimuth);
    auto front = smoothStep(100.f, 62.f, turn) * smoothStep(0.45f, 0.f, spot.under);
    auto height = spot.height;
    auto d = height - mouthLine;
    auto isUpper = d > 1e-6f || (d > -1e-6f && spot.isUpper);
    auto half = mouthHalfWidth();

    if (front > 0.f)
    {
        auto x = place.x;
        auto ax = std::abs(x);
        auto side = sideOf(x);
        auto shift = Vec3 {};

        // The mouth.
        auto belowEyes = smoothStep(0.046f, 0.034f, height);
        auto u = std::min(ax / half, 1.f);
        auto p = std::sqrt(1.f - u * u);
        auto corner = bell(ax - half, 0.0150f) * bell(d, 0.0150f);
        auto around = std::exp(-std::pow((x / 0.037f) * (x / 0.037f)
                                             + (d / 0.026f) * (d / 0.026f),
                                         2.f))
                      * belowEyes;
        auto nearUpper = isUpper ? smoothStep(0.022f, 0.f, d) : 0.f;
        auto nearLower = isUpper ? 0.f : smoothStep(0.f, 1.f, 1.f + d / 0.016f);

        shift.x += side * corner * belowEyes
                   * (0.0068f * face.wide + 0.0062f * face.smile
                      - 0.0030f * (1.f - shape.openCorners) * face.jaw);
        shift.x -= x * 0.36f * around * face.round;
        shift.z += 0.0062f * around * bell(x, 0.024f) * face.round;
        shift.y += nearUpper * p
                   * (0.0018f * face.round + 0.0052f * face.raise + 0.0030f * face.jaw
                      + 0.0014f * face.wide + 0.0022f * face.smile + 0.005f * face.part);
        shift.y -= nearLower * p
                   * (0.0042f * face.round + 0.0062f * face.drop + 0.0016f * face.wide
                      + 0.0015f * face.smile + 0.007f * face.part);

        // Lips thin out and lie on the teeth as the jaw goes down, the red with
        // them: a loose lower lip hangs like a ring.
        if (isUpper)
            shift.y -= 0.0012f * p * face.jaw * bell(d - 0.0080f * shape.lips, 0.0040f);
        else
        {
            // A full one keeps more of its red.
            auto thinner = p * face.jaw / shape.lowerLip;
            shift.y += 0.0042f * thinner * bell(d + 0.0105f * shape.lips, 0.0050f);
            shift.z -= 0.0034f * nearLower * thinner;
        }

        if (isUpper)
        {
            auto bared = shape.upperTeeth * nearUpper * p;
            shift.y += bared * (0.0055f * face.jaw + 0.0030f * face.raise);
            shift.z -= bared * (0.0030f * face.jaw + 0.0028f * face.raise);
        }
        else
            shift.y += shape.upperTeeth * nearLower * p
                       * (0.0052f * face.jaw + 0.0044f * face.drop);

        shift.y += 0.0010f * shape.crooked * x / 0.0255f * belowEyes
                   * bell(x, 0.040f) * bell(d - 0.012f, 0.024f);

        // Strain: the cheeks go up under the eyes, the corners back, the
        // nostrils wide.
        auto bunched = bell(ax - 0.0370f, 0.0165f) * bell(height - 0.0330f, 0.0150f);
        shift.y += 0.0048f * face.strain * bunched;
        shift.z += 0.0034f * face.strain * bunched;
        shift.x += side * 0.0030f * face.strain * corner * belowEyes;
        shift.x += side * 0.0014f * face.strain * bell(ax - 0.0135f, 0.0060f)
                   * bell(height - 0.0235f, 0.0070f);

        auto apple = bell(ax - 0.041f, 0.0170f) * bell(height - 0.026f, 0.0170f);
        shift.y += face.smile * (0.0072f * corner * belowEyes + 0.0034f * apple);
        shift.z += 0.0030f * face.smile * apple;
        shift.y += 0.0022f * face.raise * bell(ax - 0.0140f, 0.0100f)
                   * bell(height - 0.0240f, 0.0100f);
        shift.z -= 0.0022f * face.jaw * bell(ax - 0.044f, 0.012f)
                   * bell(height + 0.002f, 0.020f) * belowEyes;

        // The brows. Both sides meet in a middle that stays put, for each side
        // is a mesh of its own.
        auto across = smoothStep(0.f, 0.013f, ax) * smoothStep(0.078f, 0.055f, ax);
        auto up = across * smoothStep(0.073f, 0.087f, height)
                  * smoothStep(0.137f, 0.095f, height);
        auto down = across * smoothStep(0.072f, 0.086f, height)
                    * smoothStep(0.118f, 0.093f, height);
        auto inner = smoothStep(0.040f, 0.012f, ax);
        shift.y += 0.0066f * face.browUp * up;
        shift.y -= face.browDown * down * (0.0042f + 0.0040f * inner);
        shift.x -= side * 0.0042f * face.browDown * down * inner;
        shift.z += 0.0022f * face.browDown * down;
        shift.y -= 0.0030f * face.strain * down * inner;
        shift.x -= side * 0.0024f * face.strain * down * inner;

        auto newX = x + shift.x * front;
        auto newHeight = height + shift.y * front;
        auto slide = std::clamp(frontDepth(newX, newHeight) - frontDepth(x, height),
                                -0.012f,
                                0.012f);
        auto swell = fullness(x, height) * front;
        auto depth = sculpted(x, height, isUpper, face) * front;

        // The lids lie on the eyeball.
        auto scale = shape.eyes;
        auto outwards = ax - eyeX;
        auto dy = height - eyeLine;
        auto lidUp = dy > 1e-6f || (dy > -1e-6f && spot.isUpper);
        auto tall = scale * (lidUp ? upperLid : lowerLid);
        auto newDy = dy;

        if (std::abs(dy) < tall)
        {
            auto edge = lidEdge(outwards, lidUp, face.blink, scale, shape.heavyLids);
            auto end = lidUp ? tall : -tall;
            newDy = edge + (end - edge) * std::abs(dy) / tall;
        }

        auto rx = outwards / (0.0188f * scale);
        auto ry = dy / (tall * 1.12f);
        auto onEye = 1.f - smoothStep(0.6f, 1.f, std::sqrt(rx * rx + ry * ry));

        auto nose = broadNose(x, height) * (shape.noseSoftness * front);

        place.x += shift.x * front + side * swell + nose.x;
        place.y += shift.y * front + newDy - dy + 0.085f * outwards * onEye + nose.y;
        place.z += depth + shift.z * front + slide * front + nose.z;

        if (onEye > 0.f)
        {
            auto centre = eyeCentre(0);
            auto lid = eyeRadius() + 0.0011f;
            auto ball = lid * lid - outwards * outwards - newDy * newDy;
            auto top = centre.z + lid;
            auto socket = top - (outwards < 0.f ? 0.0042f : 0.0074f)
                          - 25.f * newDy * newDy;
            auto lidZ = smoothMax(centre.z + std::sqrt(std::max(ball, 0.f)), socket, 0.0016f);

            if (lidUp)
                lidZ -= 0.0009f * (1.f - 0.7f * face.blink)
                        * bell(newDy - 0.0092f * scale, 0.0016f);

            place.z += (lidZ - place.z) * onEye;
        }
    }

    // The jaw's turn, shared out over the skin around the mouth.
    if (face.jaw != 0.f && turn < 112.f)
    {
        // By where the point is at rest, so that both lips still meet at the
        // corners when these move inwards.
        auto u = std::min(std::abs(restX) / half, 1.f);
        auto p = std::pow(1.f - u * u, 0.56f - 0.08f * shape.openCorners);
        auto corner = 0.44f - 0.14f * shape.openCorners;
        auto weight = 0.f;

        if (isUpper)
            weight = corner * (1.f - p) * (1.f - smoothStep(0.f, 0.034f, d));
        else
        {
            auto edge = corner + (1.f - corner) * p;
            weight = edge + (1.f - edge) * smoothStep(0.f, 0.018f, -d);
        }

        weight *= smoothStep(112.f, 72.f, turn) * smoothStep(1.f, 0.15f, spot.under);
        auto from = place - jawHinge();
        place += (turnX(jawDegrees * face.jaw) * from - from) * weight;
    }

    return place;
}

Vec3 HeadSurface::normal(const SkinSpot& spot) const
{
    auto move = [&](float azimuth, float height)
    {
        auto next = spot;
        next.azimuth += azimuth;
        next.height += height;
        return point(next);
    };

    if (spot.height > domeHeight(88.f))
        return {0.f, 1.f, 0.f};

    if (cage)
        return cage->normal(spot);

    return normalize(cross(move(0.6f, 0.f) - move(-0.6f, 0.f),
                           move(0.f, 0.0008f) - move(0.f, -0.0008f)));
}

SkinSpot HeadSurface::spotAt(float x, float height) const
{
    return {std::atan2(x, frontDepth(x, height)) / radians, height};
}

Vec3 HeadSurface::pushedOut(const Vec3& point, float clearance, float farthest) const
{
    auto result = pushedOffEgg(point, clearance, farthest);
    return cage ? cage->lifted(*this, result, clearance) : result;
}

Vec3 HeadSurface::pushedOffEgg(const Vec3& point, float clearance, float farthest) const
{
    if (point.y < jawLine)
        return point;

    if (farthest > clearance && point.y > 0.03f)
    {
        auto inside = pushedOffEgg(point, farthest, 0.f);

        // Beyond the farthest: brought back to it, along the same line.
        if (length(inside - point) < 1e-6f)
        {
            auto section = sectionAt(std::min(point.y, domeStart));
            auto depth = (point.z >= 0.f ? section.front : section.back) + farthest;
            auto width = section.width + farthest;
            auto up = std::max(0.f, point.y - domeStart)
                      / (0.08f * shape.forehead + farthest);
            auto share = std::sqrt((point.x / width) * (point.x / width)
                                   + (point.z / depth) * (point.z / depth) + up * up);
            auto centre = Vec3 {0.f, std::min(point.y, domeStart), 0.f};
            return centre + (point - centre) / std::max(share, 1.f);
        }
    }

    auto section = sectionAt(std::min(point.y, domeStart));
    auto depth = (point.z >= 0.f ? section.front : section.back) + clearance;
    auto width = section.width + clearance;
    auto up = std::max(0.f, point.y - domeStart) / (0.08f * shape.forehead + clearance);
    auto share = std::sqrt((point.x / width) * (point.x / width)
                           + (point.z / depth) * (point.z / depth) + up * up);

    if (share >= 1.f || share < 1e-3f)
        return point;

    auto centre = Vec3 {0.f, std::min(point.y, domeStart), 0.f};
    return centre + (point - centre) / share;
}

Vector<FaceShape> targetShapes(FaceRegion region, bool isSculpted)
{
    auto shapes = Vector<FaceShape> {};
    shapes.add(FaceShape {});

    if (region == FaceRegion::Lower)
    {
        shapes.add({.jaw = 1.f});
        shapes.add({.wide = 1.f});
        shapes.add({.round = 1.f});
        shapes.add({.smile = 1.f});
        shapes.add({.raise = 1.f});
        shapes.add({.drop = 1.f});
        shapes.add(isSculpted ? FaceShape {.bared = 1.f} : FaceShape {.strain = 1.f});
        return shapes;
    }

    shapes.add({.blink = 0.5f});
    shapes.add({.blink = 1.f});
    shapes.add({.browUp = 1.f});
    shapes.add({.browDown = 1.f});
    shapes.add({.smile = 1.f});
    shapes.add({.raise = 1.f});
    shapes.add({.strain = 1.f});
    return shapes;
}

Primitive joinedOnFace(const HeadSurface& surface,
                       const Vector<Rooted>& pieces,
                       FaceRegion region)
{
    auto result = Primitive {};
    auto shapes = targetShapes(region, surface.getCage() != nullptr);
    result.morphTargets.resize(shapes.size());

    for (const auto& piece: pieces)
    {
        auto base = static_cast<std::uint32_t>(result.vertices.size());

        for (const auto& vertex: piece.mesh.vertices)
            result.vertices.add(vertex);

        for (auto index: piece.mesh.indices)
            result.indices.add(base + index);

        auto rest = surface.point(piece.root);

        for (int i = 0; i < shapes.size(); ++i)
        {
            auto move = i == 0 ? Vec3 {} : surface.point(piece.root, shapes[i]) - rest;
            auto& target = result.morphTargets[i];
            auto count = target.positions.size() + piece.mesh.vertices.size();
            target.positions.resize(count, move);
            target.normals.resize(count, Vec3 {});
        }
    }

    result.bounds = Shapes::boundsOf(result);
    return result;
}

NodeHandle addOnFace(StageBuilder& builder,
                     const std::string& name,
                     Primitive mesh,
                     MaterialHandle material,
                     NodeHandle parent)
{
    auto weights = Vector<float> {};
    weights.resize(mesh.morphTargets.size(), 0.f);
    weights[0] = 1.f;

    auto node = builder.add(name, std::move(mesh), material, {}, parent);
    auto& model = builder.getModel();
    model.nodes[node.index].weights = weights;
    model.meshes[model.nodes[node.index].meshIndex].weights = weights;
    return node;
}

FacePose blend(const FacePose& from, const FacePose& to, float amount)
{
    auto mix = [amount](float a, float b) { return a + (b - a) * amount; };
    auto result = FacePose {};
    result.jawOpen = mix(from.jawOpen, to.jawOpen);
    result.mouthWide = mix(from.mouthWide, to.mouthWide);
    result.mouthRound = mix(from.mouthRound, to.mouthRound);
    result.smile = mix(from.smile, to.smile);
    result.upperLipRaise = mix(from.upperLipRaise, to.upperLipRaise);
    result.lowerLipDrop = mix(from.lowerLipDrop, to.lowerLipDrop);
    result.teethBared = mix(from.teethBared, to.teethBared);
    result.strain = mix(from.strain, to.strain);
    result.gaze = lerp(from.gaze, to.gaze, amount);

    for (auto side: {0, 1})
    {
        result.brows[side] = mix(from.brows[side], to.brows[side]);
        result.lids[side] = mix(from.lids[side], to.lids[side]);
    }

    return result;
}

FacePose added(const FacePose& base, const FacePose& extra, float amount)
{
    auto sum = base;
    sum.jawOpen += extra.jawOpen;
    sum.mouthWide += extra.mouthWide;
    sum.mouthRound += extra.mouthRound;
    sum.smile += extra.smile;
    sum.upperLipRaise += extra.upperLipRaise;
    sum.lowerLipDrop += extra.lowerLipDrop;
    sum.teethBared += extra.teethBared;
    sum.strain += extra.strain;
    sum.gaze += extra.gaze;

    for (auto side: {0, 1})
    {
        sum.brows[side] += extra.brows[side];
        sum.lids[side] += extra.lids[side];
    }

    return blend(base, sum, amount);
}

float restedLid(float asked)
{
    constexpr auto rest = 0.17f;
    constexpr auto wide = 0.2f;

    // Wide open is as wide as ever.
    if (asked < 0.f)
        return rest + (asked - rest) * smoothStep(0.f, wide, -asked);

    // Lids that a face lowers a little are not lowered twice.
    return std::min(std::hypot(rest, asked), 1.f);
}

void applyFacePose(StagePose& pose, const HeadParts& head, const FacePose& face)
{
    auto unit = [](float value) { return std::clamp(value, 0.f, 1.f); };
    auto jaw = std::clamp(face.jawOpen, 0.f, 1.35f);
    auto smile = unit(face.smile);
    auto raise = unit(face.upperLipRaise);
    auto strain = unit(face.strain);
    auto isSculpted = head.isSculpted;
    float lower[] = {1.f,
                     jaw,
                     unit(face.mouthWide) + (isSculpted ? strainWide * strain : 0.f),
                     unit(face.mouthRound),
                     smile + (isSculpted ? strainSmile * strain : 0.f),
                     raise,
                     unit(face.lowerLipDrop),
                     isSculpted ? unit(face.teethBared) : strain};

    for (auto node: head.lowerFace)
        for (int i = 0; i < 8; ++i)
            pose.setMorphWeight(node, i, lower[i]);

    for (auto side: {0, 1})
    {
        // Through the half-shut shape, for the lid goes round the eyeball.
        auto asked = std::clamp(face.lids[side], -0.4f, 1.f);
        auto lid = isSculpted ? restedLid(asked) : asked;
        auto shut = std::max(0.f, 2.f * lid - 1.f);
        auto half = lid < 0.5f ? 2.f * lid : 1.f - shut;
        auto brow = std::clamp(face.brows[side], -1.f, 1.f);
        float upper[] = {1.f,
                         half,
                         shut,
                         std::max(0.f, brow),
                         std::max(0.f, -brow),
                         smile,
                         raise,
                         unit(face.strain)};

        for (auto node: head.upperFace[side])
            for (int i = 0; i < 8; ++i)
                pose.setMorphWeight(node, i, upper[i]);

        auto across = std::clamp(face.gaze.x, -35.f, 35.f);
        auto up = std::clamp(face.gaze.y, -25.f, 25.f);
        pose.turn(head.eyes[side], turnY(across) * turnX(-up));
    }

    // The skin takes the straight way to wide open, not the hinge's arc: the
    // teeth keep up with it.
    auto teeth = Vec3 {0.f, HeadSurface::mouthLine, 0.09f} - HeadSurface::jawHinge();
    auto open = turnX(head.jawDegrees) * teeth;
    auto turned = turnX(head.jawDegrees * jaw);
    auto placement = pose.rest(head.jaw);
    placement.translation += teeth + (open - teeth) * jaw - turned * teeth;
    placement.rotation = turned;
    pose.place(head.jaw, placement);
}

FacePose expression(Expression name)
{
    switch (name)
    {
        case Expression::Neutral:
            return {};
        case Expression::OpenVowel:
            return {.jawOpen = 0.58f,
                    .mouthWide = 0.18f,
                    .upperLipRaise = 0.22f,
                    .brows = {0.25f, 0.25f}};
        case Expression::MidVowel:
            return {.jawOpen = 0.34f,
                    .mouthWide = 0.45f,
                    .upperLipRaise = 0.28f,
                    .lowerLipDrop = 0.25f,
                    .brows = {0.15f, 0.15f}};
        case Expression::ClosedVowel:
            return {.jawOpen = 0.12f,
                    .mouthWide = 0.8f,
                    .smile = 0.12f,
                    .upperLipRaise = 0.3f,
                    .lowerLipDrop = 0.55f};
        case Expression::RoundVowel:
            return {.jawOpen = 0.42f, .mouthRound = 0.62f, .brows = {0.3f, 0.3f}};
        case Expression::PursedVowel:
            return {.jawOpen = 0.1f, .mouthRound = 1.f, .brows = {0.1f, 0.1f}};
        case Expression::LipConsonant:
            return {.mouthWide = 0.1f, .lids = {0.08f, 0.08f}};
        case Expression::TeethConsonant:
            return {.jawOpen = 0.05f,
                    .mouthWide = 0.4f,
                    .upperLipRaise = 0.35f,
                    .lowerLipDrop = 0.5f};
        case Expression::Scream:
            // The brows are past their end, to stay low where a take blends it.
            return {.jawOpen = 1.f,
                    .mouthWide = 0.35f,
                    .upperLipRaise = 0.75f,
                    .lowerLipDrop = 0.3f,
                    .brows = {-1.4f, -1.4f},
                    .lids = {0.22f, 0.22f}};
        case Expression::Snarl:
            return {.jawOpen = 0.22f,
                    .mouthWide = 0.55f,
                    .upperLipRaise = 1.f,
                    .lowerLipDrop = 0.7f,
                    .brows = {-1.f, -1.f},
                    .lids = {0.12f, 0.12f}};
        case Expression::Smile:
            return {.smile = 0.85f, .brows = {0.2f, 0.2f}, .lids = {0.08f, 0.08f}};
        case Expression::Laugh:
            return {.jawOpen = 0.45f,
                    .mouthWide = 0.35f,
                    .smile = 1.f,
                    .upperLipRaise = 0.35f,
                    .brows = {0.35f, 0.35f},
                    .lids = {0.48f, 0.48f}};
        case Expression::Concentration:
            return {.brows = {-0.6f, -0.6f}, .lids = {0.18f, 0.18f}, .gaze = {0.f, -14.f}};
        case Expression::EyesClosed:
            return {.brows = {0.15f, 0.15f}, .lids = {1.f, 1.f}};
        case Expression::Stare:
            return {.brows = {-0.35f, -0.35f}, .lids = {-0.2f, -0.2f}};
        case Expression::Strain:
            return {.strain = 1.f, .brows = {-0.7f, -0.7f}, .lids = {0.18f, 0.18f}};
    }

    return {};
}

FacePose singing(Expression sound, float loudness)
{
    auto quiet = FacePose {.jawOpen = 0.03f, .lowerLipDrop = 0.15f};
    auto level = std::clamp(loudness, 0.f, 1.f);
    return blend(quiet, expression(sound), std::sqrt(level));
}

float blinkAt(double secondsSinceStart)
{
    auto t = static_cast<float>(secondsSinceStart);

    if (t <= 0.f || t >= 0.24f)
        return 0.f;

    return t < 0.08f ? smoothStep(0.f, 0.08f, t) : smoothStep(0.24f, 0.11f, t);
}
} // namespace Avenger::Characters
