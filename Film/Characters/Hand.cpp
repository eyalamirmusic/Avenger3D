#include "Film/Characters/Hand.h"

#include "Film/Characters/HandDetail.h"
#include "Film/Characters/Lighten.h"
#include "Film/Kit/Shapes/Shapes.h"

#include <algorithm>
#include <cmath>
#include <functional>
#include <map>

namespace Avenger::Characters
{
namespace
{
using namespace Shapes;
using eacp::Maths::dot;
using Digit = HandSkeleton::Digit;
using Parts = Vector<BlendPart>;

float smooth(float from, float to, float value)
{
    auto share = std::clamp((value - from) / (to - from), 0.f, 1.f);
    return share * share * (3.f - 2.f * share);
}

float bell(float value, float middle, float width)
{
    auto distance = (value - middle) / width;
    return std::exp(-distance * distance);
}

Vec3 tinted(float redness, float shade = 1.f)
{
    return Vec3 {1.f + 0.02f * redness, 1.f - 0.22f * redness, 1.f - 0.22f * redness}
           * shade;
}

// Builds a right hand of the skeleton's size and mirrors it if need be.
class HandBuilder
{
public:
    HandBuilder(StageBuilder& builderToUse, const HandOptions& optionsToUse)
        : builder(builderToUse)
        , options(optionsToUse)
        , skeleton(makeHandSkeleton(
              optionsToUse.side, optionsToUse.size, optionsToUse.thickness))
        , unit(skeleton.scale)
    {
    }

    HandParts build(NodeHandle wrist)
    {
        auto skinSettings = Materials::SkinSettings {
            .tone = options.tone, .variation = 0.6f, .shine = 0.3f, .grazing = 0.25f};
        skin = builder.material(
            handSkin(builder,
                     skinSettings,
                     {.boniness = options.boniness, .veins = options.veins}));
        nail = builder.material("Nail", nailColour(), 0.24f);

        auto rest = handRotations(options.side, relaxedHand());
        auto result = HandParts {};
        result.skeleton = skeleton;
        result.root = add("Palm",
                          [&] { return charted(palm(), palmChart); },
                          skin,
                          {},
                          rest.wrist,
                          wrist);
        result.palmEdge = add("PalmEdge",
                              [&]
                              {
                                  return charted(
                                      palmEdge(), palmChart, skeleton.cupOrigin);
                              },
                              skin,
                              skeleton.cupOrigin,
                              rest.cup,
                              result.root);
        result.thumbWeb = add("ThumbWeb",
                              [&] { return charted(thumbWeb(), webChart); },
                              skin,
                              skeleton.digits[0].origin,
                              rest.web,
                              result.root);

        for (size_t i = 0; i < skeleton.digits.size(); ++i)
            addDigit(result, i, rest.digits[i]);

        return result;
    }

private:
    void addDigit(HandParts& result, size_t number, const std::array<Quat, 3>& rest)
    {
        static constexpr auto names =
            PerFinger<const char*> {"Thumb", "Index", "Middle", "Ring", "Little"};
        const auto& digit = skeleton.digits[number];
        auto name = std::string {names[number]};
        auto isThumb = number == 0;
        auto isOnEdge = number >= 3;
        auto parent = isOnEdge ? result.palmEdge : result.root;
        auto origin = isOnEdge ? digit.origin - skeleton.cupOrigin : digit.origin;
        auto& nodes = result.fingers[number];

        auto firstMesh = [&]
        {
            return charted(isThumb ? thumbBall(digit) : firstPart(digit),
                           handChart(number, 0));
        };
        nodes[0] = add(name + "1", firstMesh, skin, origin, rest[0], parent);
        nodes[1] = add(name + "2",
                       [&]
                       {
                           return charted(middlePart(digit, isThumb),
                                          handChart(number, 1));
                       },
                       skin,
                       {0.f, 0.f, digit.lengths[0]},
                       rest[1],
                       nodes[0]);
        nodes[2] = add(name + "3",
                       [&]
                       {
                           return charted(lastPart(digit, isThumb),
                                          handChart(number, 2));
                       },
                       skin,
                       {0.f, 0.f, digit.lengths[1]},
                       rest[2],
                       nodes[1]);
        add(name + "Nail",
            [&] { return lightenedNail(nailPlate(digit, isThumb)); },
            nail,
            {},
            {},
            nodes[2]);
    }

    // Any mesh this stage already has under the same name, or a new one.
    NodeHandle add(const std::string& part,
                   const std::function<Primitive()>& make,
                   MaterialHandle material,
                   const Vec3& position,
                   const Quat& rotation,
                   NodeHandle parent)
    {
        auto isLeft = options.side == HandSide::Left;
        auto name = std::string {isLeft ? "Left" : "Right"} + "Hand" + part;
        auto key = name + "/" + std::to_string(options.size) + "/"
                   + std::to_string(options.thickness) + "/"
                   + std::to_string(options.nailLength) + "/"
                   + std::to_string(options.boniness) + "/"
                   + std::to_string(options.veins) + "/"
                   + std::to_string(dot(options.tone, {1.f, 100.f, 10000.f}));
        auto placement = at(isLeft ? mirroredPlace(position) : position, rotation);
        const auto& meshes = builder.getModel().meshes;

        for (int i = 0; i < meshes.size(); ++i)
            if (meshes[i].name == key)
                return builder.add(name, MeshHandle {i}, placement, parent);

        auto mesh = make();

        if (isLeft)
            mesh = mirrored(std::move(mesh), Axis::X);

        return builder.add(name,
                           builder.mesh(key, std::move(mesh), material),
                           placement,
                           parent);
    }

    // Nails catch the light, and have fine lines.
    Primitive lightenedNail(Primitive mesh) const
    {
        return lightened(std::move(mesh), 0.4f, 0.0001f * unit);
    }

    // Thins a piece of skin, then lays the hand's pictures on it. `offset` is
    // where its own space lies in the chart's.
    Primitive charted(Primitive mesh, int chart, const Vec3& offset = {}) const
    {
        auto light = lightened(seamless(std::move(mesh)), 0.24f, 0.0002f * unit);
        auto girth = chart < palmChart ? unit * options.thickness : unit;
        return withHandUvs(std::move(light),
                           chart,
                           [=, unit = unit](const Vec3& point)
                           {
                               auto place = point + offset;
                               return Vec3 {
                                   place.x / girth, place.y / girth, place.z / unit};
                           });
    }

    // Without the texture seams that a blend comes with, which would keep the
    // mesh from being thinned there.
    static Primitive seamless(Primitive mesh)
    {
        using Key = std::array<float, 6>;
        auto known = std::map<Key, int> {};
        auto old = mesh.vertices;
        mesh.vertices.clear();

        for (auto& index: mesh.indices)
        {
            auto vertex = old[static_cast<int>(index)];
            vertex.uv0 = {};
            vertex.tangent = {1.f, 0.f, 0.f, 1.f};
            const auto& p = vertex.position;
            const auto& n = vertex.normal;
            auto [found, isNew] = known.try_emplace(Key {p.x, p.y, p.z, n.x, n.y, n.z},
                                                    mesh.vertices.size());

            if (isNew)
                mesh.vertices.add(vertex);

            index = static_cast<std::remove_cvref_t<decltype(index)>>(found->second);
        }

        return mesh;
    }

    // Leaner between the joints and wider at them, with flatter sides. The
    // widths at a joint are the same on both parts that meet there.
    Primitive lean(Primitive mesh,
                   float length,
                   float startRadius,
                   float endRadius,
                   bool startsAtJoint,
                   bool endsAtJoint) const
    {
        auto bony = options.boniness;
        auto shape = [=](const Vec3& point)
        {
            auto share = std::clamp(point.z / length, 0.f, 1.f);
            auto shaft = std::sin(3.14159265f * share);
            shaft *= shaft;
            auto wide = 0.f;

            if (startsAtJoint)
                wide += bell(point.z, 0.f, 0.75f * startRadius);

            if (endsAtJoint)
                wide += bell(point.z, length, 0.75f * endRadius);

            auto radius = std::sqrt(point.x * point.x + point.y * point.y) + 1e-6f;
            auto c = point.y / radius;
            auto s = point.x / radius;

            // Pushes the edges between the sides and the back out, and the
            // middle of the sides in.
            auto box = 0.045f * bony * shaft * (4.f * c * c * s * s - 0.5f);
            auto across = 1.f - 0.16f * bony * shaft + 0.055f * bony * wide + box;
            auto back = 1.f - 0.14f * bony * shaft + 0.03f * bony * wide + box;
            auto front = 1.f - 0.05f * bony * shaft + box;
            auto high = front + (back - front) * smooth(-0.3f, 0.3f, c);
            return Vec3 {point.x * across, point.y * high, point.z};
        };
        return deformed(std::move(mesh), shape);
    }

    Vec3 nailColour() const
    {
        return options.tone * 0.62f + Vec3 {0.27f, 0.16f, 0.125f};
    }

    // Sizes in the parts below are those of a hand of 0.19 m.
    Vec3 sized(float x, float y, float z) const { return Vec3 {x, y, z} * unit; }

    BlendPart bone(const Vec3& a, const Vec3& b, float radiusA, float radiusB) const
    {
        return limb(a * unit, b * unit, radiusA * unit, radiusB * unit);
    }

    Primitive melted(const Parts& parts, float cell) const
    {
        return blend(parts, {.softness = 0.009f * unit, .cell = cell * unit});
    }

    // The whole palm in one skin. Both of its pieces are cut from it, so they
    // meet without a seam while the palm is flat.
    Parts wholePalm() const
    {
        auto parts = Parts {};

        // Round about the axis that the wrist bends on, as the end of the
        // forearm is: neither comes out of the other then.
        parts.add(ball({}, sized(0.0272f, 0.019f, 0.0193f)));
        parts.add(ball(sized(0.f, -0.0005f, 0.01f), sized(0.027f, 0.0165f, 0.0193f)));
        parts.add(ball(sized(0.f, -0.0015f, 0.02f), sized(0.0268f, 0.0148f, 0.0193f)));
        parts.add(block(sized(0.003f, -0.003f, 0.024f),
                        sized(0.052f, 0.029f, 0.046f),
                        0.0125f * unit)
                      .soft(0.016f * unit));

        // The four bones in the back of the hand.
        parts.add(bone({0.012f, 0.0005f, 0.02f},
                       {0.0268f, 0.0002f, 0.0845f},
                       0.0118f,
                       0.0110f));
        parts.add(bone({0.004f, 0.0025f, 0.02f},
                       {0.0065f, 0.0021f, 0.087f},
                       0.0122f,
                       0.0113f));
        parts.add(bone({-0.005f, 0.0012f, 0.021f},
                       {-0.0135f, 0.0008f, 0.082f},
                       0.0118f,
                       0.0107f));
        parts.add(bone({-0.013f, -0.0015f, 0.021f},
                       {-0.0312f, -0.0034f, 0.0725f},
                       0.0120f,
                       0.0096f));
        parts.add(block(sized(-0.001f, -0.0072f, 0.057f),
                        sized(0.066f, 0.02f, 0.052f),
                        0.0095f * unit,
                        turnY(-6.f))
                      .soft(0.008f * unit));

        // The pads under the fingers.
        parts.add(ball(sized(0.0165f, -0.0085f, 0.085f),
                       sized(0.0215f, 0.0082f, 0.0135f),
                       turnY(8.f))
                      .soft(0.008f * unit));
        parts.add(ball(sized(-0.0205f, -0.0092f, 0.0775f),
                       sized(0.0205f, 0.0078f, 0.0125f),
                       turnY(-18.f))
                      .soft(0.008f * unit));

        // The thumb's root and the heel on the other side.
        parts.add(ball(sized(0.0165f, -0.0125f, 0.035f),
                       sized(0.0175f, 0.012f, 0.027f),
                       turnY(22.f))
                      .soft(0.012f * unit));
        parts.add(ball(sized(-0.0185f, -0.0095f, 0.035f),
                       sized(0.0135f, 0.0125f, 0.027f),
                       turnY(-12.f))
                      .soft(0.012f * unit));

        // The hollow.
        parts.add(ball(sized(-0.001f, -0.0275f, 0.057f), sized(0.013f, 0.011f, 0.021f))
                      .soft(0.012f * unit)
                      .carved());

        // The heads of the bones, which stay behind when the fingers bend.
        if (options.boniness > 0.f)
            for (size_t i = 1; i < skeleton.digits.size(); ++i)
            {
                auto bony = options.boniness;
                auto radius = 0.95f * skeleton.digits[i].radii[0] / options.thickness;
                auto centre = skeleton.digits[i].origin
                              + sized(0.f, 0.0010f + 0.0015f * bony, -0.0050f);
                parts.add(ball(centre,
                               Vec3 {0.8f, 1.f, 1.15f} * radius)
                              .soft(0.007f * unit));
            }

        return parts;
    }

    // The dips between the bones in the back of the hand, deepest just behind
    // the knuckles.
    Primitive dipped(Primitive mesh) const
    {
        auto dip = [this](const Vec3& point)
        {
            auto depth = 0.f;

            for (size_t i = 1; i + 1 < skeleton.digits.size(); ++i)
            {
                auto front = (skeleton.digits[i].origin + skeleton.digits[i + 1].origin)
                             * 0.5f;
                auto back = sized(0.004f - 0.0045f * static_cast<float>(i), 0.f, 0.02f);
                auto share = (point.z - back.z) / (front.z - back.z);
                auto x = back.x + (front.x - back.x) * share;
                auto shown = smooth(0.25f, 0.95f, share);
                depth += shown * bell(point.x, x, 0.0052f * unit);
            }

            auto onBack = smooth(0.f, 0.008f * unit, point.y);
            return point
                   - Vec3 {0.f, 0.0022f * unit * options.boniness * depth * onBack, 0.f};
        };
        return deformed(std::move(mesh), dip);
    }

    // Everything beyond a plane across the palm, to be cut away.
    BlendPart cutAway(float fromX, float toX, float fromZ) const
    {
        constexpr auto toZ = 0.14f;
        return block(sized(0.5f * (fromX + toX), 0.f, 0.5f * (fromZ + toZ)),
                     sized(toX - fromX, 0.08f, toZ - fromZ),
                     0.002f * unit)
            .soft(0.004f * unit)
            .carved();
    }

    Primitive palm() const
    {
        auto parts = wholePalm();
        parts.add(cutAway(-0.08f, -0.0085f, 0.016f));

        // What the folding edge slides over.
        parts.add(
            bone({-0.003f, -0.001f, 0.02f}, {-0.0095f, -0.003f, 0.075f}, 0.01f, 0.0075f)
                .soft(0.001f * unit));
        return colouredPalm(dipped(shadedAsOne(melted(parts, 0.0021f))), {});
    }

    // Where the palm is cut in two the edges are rounded, and would catch the
    // light as a line across the back of the hand: gives the points there the
    // normals of the uncut palm.
    Primitive shadedAsOne(Primitive mesh) const
    {
        auto whole = melted(wholePalm(), 0.0021f);
        auto isNearCut = [&](const Vec3& point)
        { return std::abs(point.x + 0.0055f * unit) < 0.009f * unit; };

        auto candidates = Vector<const EACPModels::Vertex*> {};

        for (const auto& vertex: whole.vertices)
            if (isNearCut(vertex.position))
                candidates.add(&vertex);

        for (auto& vertex: mesh.vertices)
        {
            if (!isNearCut(vertex.position))
                continue;

            auto nearest = 0.003f * unit;
            auto normal = vertex.normal;

            for (const auto* candidate: candidates)
                if (auto away = EACPModels::length(candidate->position - vertex.position);
                    away < nearest)
                {
                    nearest = away;
                    normal = candidate->normal;
                }

            if (dot(normal, vertex.normal) > 0.3f)
                vertex.normal = normal;
        }

        return withTangents(std::move(mesh));
    }

    Primitive palmEdge() const
    {
        auto parts = wholePalm();
        parts.add(cutAway(-0.0025f, 0.08f, -0.06f));
        parts.add(block(sized(0.f, 0.f, -0.026f),
                        sized(0.1f, 0.08f, 0.064f),
                        0.002f * unit)
                      .soft(0.004f * unit)
                      .carved());
        return colouredPalm(
            Shapes::transformed(dipped(shadedAsOne(melted(parts, 0.0021f))),
                                at(skeleton.cupOrigin * -1.f)),
            skeleton.cupOrigin);
    }

    Primitive colouredPalm(Primitive mesh, const Vec3& offset) const
    {
        return coloured(std::move(mesh),
                        [&, offset](const Vec3& local, const Vec3& normal)
                        { return palmColour(local + offset, normal); });
    }

    Vec3 palmColour(const Vec3& point, const Vec3& normal) const
    {
        auto redness = 0.f;

        for (size_t i = 1; i < skeleton.digits.size(); ++i)
        {
            auto away = point - skeleton.digits[i].origin;
            away.y = 0.f;
            redness += 0.5f * smooth(0.f, 0.8f, normal.y)
                       * bell(EACPModels::length(away), 0.f, 0.009f * unit);
        }

        // The inside of a hand is rosier and paler.
        // Not so at the wrist, where it meets the forearm.
        auto inside =
            smooth(0.1f, -0.7f, normal.y) * smooth(0.f, 0.03f, point.z / unit);
        auto heel = inside * smooth(0.06f, 0.035f, point.z / unit);
        return tinted(redness + 0.35f * inside + 0.35f * heel, 1.f + 0.12f * inside);
    }

    // Turns the normals at a finger's root to those of the palm where it comes
    // out of it, so the light does not jump there. Curling turns the finger about
    // its sides, so on them this holds in every pose.
    Primitive shadedFromPalm(Primitive mesh, const Digit& digit) const
    {
        const auto palm = dipped(melted(wholePalm(), 0.0021f));
        auto candidates = Vector<const EACPModels::Vertex*> {};

        for (const auto& vertex: palm.vertices)
            if (EACPModels::length(vertex.position - digit.origin)
                < 2.6f * digit.radii[0])
                candidates.add(&vertex);

        auto isDone = [&](const Vec3& point) { return point.z > 1.6f * digit.radii[0]; };

        for (auto& vertex: mesh.vertices)
        {
            if (isDone(vertex.position))
                continue;

            auto point = digit.origin + vertex.position;
            auto normal = Vec3 {};
            auto place = Vec3 {};
            auto total = 0.f;

            for (const auto* candidate: candidates)
            {
                auto away = EACPModels::length(candidate->position - point);

                if (away > 0.006f * unit)
                    continue;

                auto share = bell(away, 0.f, 0.0018f * unit) + 1e-6f;
                normal = normal + candidate->normal * share;
                place = place + candidate->position * share;
                total += share;
            }

            if (total <= 0.f || EACPModels::length(normal) < 0.1f * total)
                continue;

            normal = normalize(normal);
            auto height = std::abs(dot(point - place / total, normal));
            auto share = smooth(0.0045f * unit, 0.0005f * unit, height)
                         * smooth(1.6f, 1.1f, vertex.position.z / digit.radii[0])
                         * smooth(0.f, 0.6f, dot(normal, vertex.normal));
            vertex.normal = normalize(vertex.normal * (1.f - share) + normal * share);
        }

        return mesh;
    }

    // A finger's first part leaves the palm in the palm's own colour, or the
    // line where they meet would show.
    Primitive colouredFromPalm(Primitive mesh, const Digit& digit) const
    {
        for (auto& vertex: mesh.vertices)
        {
            auto from = palmColour(digit.origin + vertex.position, vertex.normal);
            auto share = smooth(0.6f, 1.9f, vertex.position.z / digit.radii[0]);
            auto& colour = vertex.colour;
            colour.x = std::lerp(from.x, colour.x, share);
            colour.y = std::lerp(from.y, colour.y, share);
            colour.z = std::lerp(from.z, colour.z, share);
        }

        return mesh;
    }

    // Skin that is stretched between the thumb and the index finger's bone,
    // and turns half as far as the thumb.
    Primitive thumbWeb() const
    {
        auto parts = Parts {};
        parts.add(ball(sized(0.f, 0.f, 0.019f), sized(0.0165f, 0.0105f, 0.024f)));
        parts.add(ball(sized(-0.002f, 0.001f, 0.029f), sized(0.0165f, 0.006f, 0.0155f))
                      .soft(0.012f * unit));
        return coloured(melted(parts, 0.0021f),
                        [](const Vec3&, const Vec3&) { return tinted(0.15f); });
    }

    // The thumb's first bone in its muscle.
    Primitive thumbBall(const Digit& digit) const
    {
        const auto& r = digit.radii;
        auto end = Vec3 {0.f, 0.f, digit.lengths[0]};
        auto parts = Parts {};
        parts.add(limb({}, end, 0.84f * r[0], jointWaist * r[1]));
        parts.add(ball(sized(-0.001f, -0.0035f, 0.021f),
                       sized(0.0143f, 0.0125f, 0.024f))
                      .soft(0.01f * unit));
        parts.add(joint(end, r[1]));
        auto widened = [&](const Vec3& point)
        {
            auto wide = bell(point.z, end.z, 0.75f * r[1]) * options.boniness;
            return Vec3 {point.x * (1.f + 0.055f * wide),
                         point.y * (point.y > 0.f ? 1.f + 0.03f * wide : 1.f),
                         point.z};
        };
        return colouredFinger(deformed(melted(parts, 0.0019f), widened),
                              digit.lengths[0],
                              r[1],
                              0.5f);
    }

    Primitive firstPart(const Digit& digit) const
    {
        const auto& r = digit.radii;
        auto length = digit.lengths[0];
        auto end = Vec3 {0.f, 0.f, length};
        auto parts = Parts {};
        parts.add(limb({}, end, 0.99f * r[0], jointWaist * r[1]));

        // As high as the bone's head in the palm, so that the finger runs out
        // of the knuckle without a step.
        parts.add(ball({0.f, 0.0022f * unit * options.boniness, 0.001f * unit},
                       Vec3 {0.82f, 0.97f, 1.1f} * r[0])
                      .soft(0.004f * unit));

        // Slim behind the middle joint, full underneath.
        parts.add(ball({0.f, -0.13f * r[0], 0.47f * length},
                       {0.96f * r[0], 0.93f * r[0], 0.42f * length})
                      .soft(0.005f * unit));
        parts.add(joint(end, r[1]));
        auto shaped = lean(melted(parts, 0.0015f), length, r[0], r[1], false, true);
        auto coloured = colouredFromPalm(
            colouredFinger(std::move(shaped), length, r[1], 0.5f), digit);
        return shadedFromPalm(std::move(coloured), digit);
    }

    // Both parts that meet at a joint end in this ball, which looks the same
    // however far it is bent, so there is no step between them.
    static constexpr auto jointWaist = 0.97f;

    // The outer part's ball is a hair smaller, so that the two do not flicker.
    static constexpr auto inner = 0.992f;

    BlendPart joint(const Vec3& centre, float radius) const
    {
        return ball(centre, Vec3 {1.f, 0.955f, 0.955f} * radius)
            .soft(0.0012f * unit);
    }

    Primitive middlePart(const Digit& digit, bool isThumb) const
    {
        const auto& r = digit.radii;
        auto length = digit.lengths[1];
        auto end = Vec3 {0.f, 0.f, length};
        auto parts = Parts {};
        parts.add(limb({}, end, jointWaist * inner * r[1], jointWaist * r[2]));
        parts.add(ball({0.f, -0.13f * r[2], 0.5f * length},
                       {(isThumb ? 1.04f : 1.f) * r[2], 0.97f * r[2], 0.42f * length})
                      .soft(0.004f * unit));
        parts.add(joint({}, inner * r[1]));
        parts.add(joint(end, r[2]));
        return colouredFinger(lean(melted(parts, 0.0014f), length, r[1], r[2], true, true),
                              length,
                              r[2],
                              0.4f);
    }

    // The nail's middle line over the bone, from its root to its free edge.
    struct NailBed
    {
        float root = 0.f;
        float edge = 0.f;
        float halfWidth = 0.f;
        float slope = 0.f;
        float height = 0.f;
        float radius = 0.f;

        float topAt(float x, float z) const
        {
            auto bend = std::min(std::abs(x) / radius, 0.95f);
            auto along = (z - root) / (edge - root);
            return height - slope * (z - root) - 0.07f * radius * along * along
                   - radius * (1.f - std::sqrt(1.f - bend * bend));
        }
    };

    NailBed nailBedOf(const Digit& digit, bool isThumb) const
    {
        const auto& r = digit.radii;
        auto length = digit.lengths[2];
        auto bed = NailBed {};
        auto outline = nailOutline(digit, isThumb);
        bed.root = outline.root;
        bed.edge = outline.edge;
        bed.halfWidth = outline.halfWidth;
        bed.radius = (isThumb ? 1.08f : 1.02f) * r[3];
        bed.slope = (jointWaist * r[2] - r[3]) / (length - r[3]);
        bed.height = jointWaist * r[2] - bed.slope * bed.root + 0.0005f * unit;
        return bed;
    }

    Primitive lastPart(const Digit& digit, bool isThumb) const
    {
        const auto& r = digit.radii;
        auto length = digit.lengths[2];
        auto tip = Vec3 {0.f, 0.f, length - r[3]};
        auto parts = Parts {};
        parts.add(limb({}, tip, jointWaist * inner * r[2], r[3]));
        parts.add(ball({0.f, -0.13f * r[3], 0.56f * length},
                       {(isThumb ? 1.16f : 1.09f) * r[3], r[3], 0.36f * length})
                      .soft(0.0025f * unit));
        parts.add(joint({}, inner * r[2]));

        // Only its joint: the pad and the nail stay where the fingertip is.
        auto widened = [&](const Vec3& point)
        {
            auto wide = bell(point.z, 0.f, 0.75f * r[2]) * options.boniness;
            return Vec3 {point.x * (1.f + 0.055f * wide),
                         point.y * (point.y > 0.f ? 1.f + 0.03f * wide : 1.f),
                         point.z};
        };
        return colouredFinger(
            deformed(melted(parts, 0.00105f), widened), length, r[3], 0.6f);
    }

    Primitive nailPlate(const Digit& digit, bool isThumb) const
    {
        auto bed = nailBedOf(digit, isThumb);
        auto tip = bed.edge + options.nailLength;
        auto length = tip - bed.root;
        auto middle = 0.5f * (tip + bed.root);

        auto settings = BlobSettings {};
        settings.boxinessAbove = 0.62f;
        settings.detail = 14;
        settings.deform = [bed, middle](const Vec3& point)
        {
            auto z = point.z + middle;
            return Vec3 {point.x, bed.topAt(point.x, z) + point.y, z};
        };
        auto mesh =
            blob({2.f * bed.halfWidth, 0.0011f * unit, length}, settings);

        return coloured(
            std::move(mesh),
            [bed, unit = unit](const Vec3& point, const Vec3&)
            {
                auto curve = point.x / bed.halfWidth;
                auto z = point.z + 0.0012f * unit * curve * curve;
                auto freeEdge = smooth(bed.edge - 0.0016f * unit,
                                       bed.edge - 0.0010f * unit,
                                       z);
                auto moon = smooth(0.0042f * unit, 0.0028f * unit, z - bed.root);
                auto pale = std::max(freeEdge, 0.35f * moon);
                return Vec3 {0.97f, 0.8f, 0.78f} * (1.f - pale)
                       + Vec3 {1.12f, 1.12f, 1.06f} * pale;
            });
    }

    // Redder at the joints and the fingertip, darker in the folds under and
    // over the joints.
    Primitive colouredFinger(Primitive mesh,
                             float length,
                             float radius,
                             float redness) const
    {
        return coloured(
            std::move(mesh),
            [=](const Vec3& point, const Vec3& normal)
            {
                auto atEnd = bell(point.z, length, 0.9f * radius);
                auto atStart = bell(point.z, 0.f, 0.9f * radius);
                auto back = smooth(-0.3f, 0.6f, normal.y);
                auto front = smooth(0.f, -0.7f, normal.y);
                auto red = redness * (atEnd * (0.5f + 0.5f * back) + 0.7f * atStart)
                           + 0.3f * front;
                return tinted(red, 1.f + 0.1f * front - 0.05f * back * atEnd);
            });
    }

    StageBuilder& builder;
    HandOptions options;
    HandSkeleton skeleton;
    float unit = 1.f;
    MaterialHandle skin;
    MaterialHandle nail;
};
} // namespace

HandParts
    addHand(StageBuilder& builder, const HandOptions& options, NodeHandle wrist)
{
    return HandBuilder {builder, options}.build(wrist);
}

void applyHandPose(StagePose& pose, const HandParts& parts, const HandPose& hand)
{
    auto rotations = handRotations(parts.skeleton.side, hand);

    auto turn = [&](NodeHandle node, const Quat& rotation)
    { pose.place(node, at(pose.rest(node).translation, rotation)); };

    turn(parts.root, rotations.wrist);
    turn(parts.palmEdge, rotations.cup);
    turn(parts.thumbWeb, rotations.web);

    for (size_t i = 0; i < parts.fingers.size(); ++i)
        for (size_t j = 0; j < 3; ++j)
            turn(parts.fingers[i][j], rotations.digits[i][j]);
}
} // namespace Avenger::Characters
