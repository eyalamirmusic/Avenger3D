#include "Film/Props/Cables.h"

#include "Film/Kit/Materials/Materials.h"
#include "Film/Kit/Shapes/Shapes.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace Avenger::Props
{
namespace
{
using namespace Shapes;

constexpr auto pi = std::numbers::pi_v<float>;
constexpr auto down = Vec3 {0.f, -1.f, 0.f};

// How far the bare cable reaches back into the plug's sleeve.
constexpr auto tuck = 0.01f;

struct PlugMaterials
{
    MaterialHandle metal;
    MaterialHandle sleeve;
};

// Where the cable leaves an end's plug, and which way.
struct Exit
{
    Vec3 position;
    Vec3 direction;
};

Vec3 levelled(const Vec3& vector)
{
    return {vector.x, 0.f, vector.z};
}

Vec3 directionOr(const Vec3& vector, const Vec3& otherwise)
{
    return length(vector) > 1e-5f ? normalize(vector) : otherwise;
}

float lengthOf(const Vector<Vec3>& path)
{
    auto sum = 0.f;

    for (int i = 1; i < path.size(); ++i)
        sum += length(path[i] - path[i - 1]);

    return sum;
}

// Between -1 and 1, the same for the same numbers.
float scatter(int seed, int index)
{
    auto value = std::sin(static_cast<float>(seed) * 12.9898f
                          + static_cast<float>(index) * 78.233f)
                 * 437.585f;
    return 2.f * (value - std::floor(value)) - 1.f;
}

// Fills in the directions that were left out.
CableEnd resolved(CableEnd end, const Vec3& other)
{
    auto towards = directionOr(levelled(other - end.position), {1.f, 0.f, 0.f});
    end.outwards = directionOr(end.outwards, towards);

    auto fallback = std::abs(end.outwards.y) > 0.7f ? towards : down;
    end.leaving = directionOr(end.leaving, fallback);
    return end;
}

Exit exitOf(const CableEnd& end)
{
    if (end.plug == PlugKind::Straight)
        return {end.position + end.outwards * (0.07f - tuck), end.outwards};

    if (end.plug == PlugKind::Angled)
        return {end.position + end.outwards * 0.0105f + end.leaving * (0.05f - tuck),
                end.leaving};

    return {end.position, end.outwards};
}

// About +Y, the socket's face at y = 0.
Primitive plugTip()
{
    return lathe({{0.f, -0.03f, Corner::Smooth},
                  {0.0016f, -0.0294f, Corner::Smooth},
                  {0.0031f, -0.0265f, Corner::Smooth},
                  {0.0023f, -0.0235f},
                  {0.0031f, -0.0215f},
                  {0.0031f, 0.0005f},
                  {0.f, 0.0005f}},
                 {.segments = 24});
}

Primitive straightBarrel()
{
    return lathe({{0.f, 0.0004f},
                  {0.0062f, 0.0004f},
                  {0.0062f, 0.0045f},
                  {0.0055f, 0.0052f},
                  {0.0055f, 0.0066f},
                  {0.0071f, 0.0076f},
                  {0.0071f, 0.0405f},
                  {0.0064f, 0.0415f},
                  {0.0064f, 0.0428f},
                  {0.007f, 0.0436f},
                  {0.0066f, 0.0475f},
                  {0.f, 0.0475f}},
                 {.segments = 40, .edge = 0.0004f, .edgeSegments = 2});
}

// The rubber sleeve that keeps the cable from kinking, ribbed.
Primitive strainRelief(float start, float end)
{
    auto profile = Vector<ProfilePoint> {{0.f, start}, {0.0056f, start}};
    constexpr auto ribs = 5;

    for (int i = 0; i < ribs; ++i)
    {
        auto along = (static_cast<float>(i) + 0.5f) / static_cast<float>(ribs);
        auto width = 0.0055f - 0.0013f * along;
        auto rib = (end - start) / static_cast<float>(ribs);
        auto middle = start + (end - start) * along;
        profile.add({width, middle});
        profile.add({width - 0.0007f, middle + 0.15f * rib});
        profile.add({width - 0.0007f, middle + 0.4f * rib});
    }

    profile.add({0.0039f, end});
    profile.add({0.f, end});
    return lathe(profile, {.segments = 24});
}

Primitive angledHead()
{
    return lathe({{0.f, 0.0004f},
                  {0.0062f, 0.0004f},
                  {0.0062f, 0.003f},
                  {0.0078f, 0.0035f},
                  {0.0078f, 0.0175f},
                  {0.f, 0.0175f}},
                 {.segments = 36, .edge = 0.0006f, .edgeSegments = 2});
}

NodeHandle addPlug(StageBuilder& builder,
                   const std::string& name,
                   const CableEnd& end,
                   const PlugMaterials& materials,
                   NodeHandle parent)
{
    if (end.plug == PlugKind::None)
        return {};

    auto rotation = pointYAlong(end.outwards);
    auto root = builder.group(name, at(end.position, rotation), parent);
    builder.add("Tip", plugTip(), materials.metal, {}, root);

    if (end.plug == PlugKind::Straight)
    {
        builder.add("Barrel", straightBarrel(), materials.metal, {}, root);
        builder.add(
            "Sleeve", strainRelief(0.047f, 0.07f), materials.sleeve, {}, root);
        return root;
    }

    auto sideways = rotation.inverse() * end.leaving;
    auto side = at({0.f, 0.0105f, 0.f}, pointYAlong(sideways));
    builder.add("Head", angledHead(), materials.metal, {}, root);
    builder.add("Side",
                frustum(0.0064f, 0.0058f, 0.026f, {.edge = 0.0005f, .segments = 32}),
                materials.metal,
                side,
                root);
    builder.add("Sleeve", strainRelief(0.0255f, 0.05f), materials.sleeve, side, root);
    return root;
}

// Where a cable that leaves an end first lies on the floor, having hung down
// from there: adds the points on the way.
void addDescent(Vector<Vec3>& points, const Exit& exit, const Vec3& other, float ground)
{
    auto height = std::max(0.f, exit.position.y - ground);
    auto towards = directionOr(levelled(other - exit.position), {1.f, 0.f, 0.f});
    auto level = levelled(exit.direction);
    auto away = length(level) > 0.2f ? normalize(level) : towards;
    auto room = 0.3f * length(levelled(other - exit.position));
    auto reach = std::min(0.045f + 0.2f * height, std::max(room, 0.02f));

    points.add(exit.position);

    if (height > 0.08f)
    {
        auto drop = std::min(0.06f, 0.25f * height);
        auto lead = exit.position + exit.direction * 0.035f + down * (0.15f * drop);
        points.add(lead);
        points.add(exit.position + away * (0.55f * reach) + exit.direction * 0.02f
                   + down * (0.5f * height));
        points.add(exit.position + away * (0.72f * reach) + down * (0.86f * height));
    }

    auto landing = exit.position + away * reach;
    landing.y = ground;
    points.add(landing);

    // A plug that points away from where the cable has to go: around in a bow.
    if (dot(away, towards) > -0.2f || length(levelled(other - landing)) < 0.25f)
        return;

    auto across = Vec3 {-away.z, 0.f, away.x};

    if (dot(across, towards) < 0.f)
        across = across * -1.f;

    points.add(landing + away * 0.045f + across * 0.035f);
    points.add(landing + away * 0.03f + across * 0.1f);
    points.add(landing + away * -0.05f + across * 0.15f);
}

// Points on the floor between two others, to and fro across the straight way.
void addWandering(Vector<Vec3>& points,
                  const Vec3& start,
                  const Vec3& finish,
                  const CableOptions& options)
{
    auto way = levelled(finish - start);
    auto distance = length(way);

    if (distance < 0.12f)
        return;

    auto across = normalize(Vec3 {-way.z, 0.f, way.x});
    auto lobes = std::max(1.f, std::round(distance / 0.8f));

    // A sine of amplitude a and wave number k is (a k)^2 / 4 longer than its
    // chord.
    auto wave = pi * lobes / distance;
    auto amplitude = 2.f * std::sqrt(std::max(0.f, options.slack)) / wave;
    auto side = scatter(options.seed, 0) < 0.f ? -1.f : 1.f;
    auto count = static_cast<int>(lobes) * 4;

    for (int i = 1; i < count; ++i)
    {
        auto along = static_cast<float>(i) / static_cast<float>(count);
        auto lobe = std::sin(pi * lobes * along);
        auto uneven = 1.f + 0.35f * scatter(options.seed, i);
        auto shift = 0.12f * scatter(options.seed, i + 100) / static_cast<float>(count);
        points.add(start + way * (along + shift)
                   + across * (side * amplitude * lobe * uneven));
    }
}

void keepAbove(Vector<Vec3>& path, float height)
{
    for (auto& point: path)
        point.y = std::max(point.y, height);
}

Vector<Vec3> evenlySpaced(const Vector<Vec3>& path, float spacing)
{
    auto total = lengthOf(path);
    auto count = std::max(4, static_cast<int>(std::ceil(total / spacing)));
    auto step = total / static_cast<float>(count);
    auto result = Vector<Vec3> {path[0]};
    auto walked = 0.f;

    for (int i = 1; i < path.size(); ++i)
    {
        auto way = path[i] - path[i - 1];
        auto span = length(way);

        while (result.size() < count
               && walked + span >= step * static_cast<float>(result.size()))
        {
            auto along = (step * static_cast<float>(result.size()) - walked) / span;
            result.add(path[i - 1] + way * along);
        }

        walked += span;
    }

    result.add(path[path.size() - 1]);
    return result;
}

// A cable is stiff: takes out the bends that are tighter than it allows. The ends
// stay where they are and keep their directions.
Vector<Vec3> relaxed(Vector<Vec3> path, float ground)
{
    constexpr auto rounds = 24;

    for (int round = 0; round < rounds; ++round)
    {
        auto before = path;

        for (int i = 2; i + 2 < path.size(); ++i)
            path[i] = before[i] * 0.5f + (before[i - 1] + before[i + 1]) * 0.25f;

        keepAbove(path, ground);
    }

    return path;
}

Vector<Vec3>
    pathBetween(const Exit& from, const Exit& to, const CableOptions& options)
{
    auto ground = options.floor + options.radius;
    auto distance = length(levelled(to.position - from.position));

    if (distance < 0.05f && options.through.empty())
    {
        auto sag = 0.02f + options.slack * length(to.position - from.position);
        auto hanging = hangingCable(from.position, to.position, sag, 32);
        keepAbove(hanging, ground);
        return hanging;
    }

    auto start = Vector<Vec3> {};
    auto finish = Vector<Vec3> {};
    auto hasThrough = !options.through.empty();
    addDescent(start, from, hasThrough ? options.through[0] : to.position, ground);
    addDescent(finish,
               to,
               hasThrough ? options.through[options.through.size() - 1] : from.position,
               ground);

    auto points = start;

    if (hasThrough)
        for (const auto& point: options.through)
            points.add(point);
    else
        addWandering(points, start[start.size() - 1], finish[finish.size() - 1], options);

    for (int i = finish.size() - 1; i >= 0; --i)
        points.add(finish[i]);

    return relaxed(evenlySpaced(Shapes::smoothCurve(points, 10), 0.008f), ground);
}

PlugMaterials plugMaterials(StageBuilder& builder, bool isBlack)
{
    auto metal = isBlack ? Materials::powderCoat(builder)
                         : Materials::nickel(builder, 0.2f);
    return {builder.material(metal), builder.material(Materials::rubber(builder))};
}

template <typename Options>
CableParts assemble(StageBuilder& builder,
                    const CableEnd& from,
                    const CableEnd& to,
                    const Options& options,
                    Primitive mesh,
                    Vector<Vec3> path)
{
    auto parts = CableParts {};
    parts.root = builder.group(options.name, {}, options.parent);
    parts.cable = builder.add("Wire",
                              std::move(mesh),
                              builder.material(Materials::rubber(builder, options.colour)),
                              {},
                              parts.root);

    auto materials = plugMaterials(builder, options.blackPlugs);
    parts.fromPlug = addPlug(builder, "FromPlug", from, materials, parts.root);
    parts.toPlug = addPlug(builder, "ToPlug", to, materials, parts.root);
    parts.length = lengthOf(path);
    parts.path = std::move(path);
    return parts;
}

// The coils around a line: the wire's middle.
Vector<Vec3> coilsAround(const Vector<Vec3>& line, const CoiledCableOptions& options)
{
    constexpr auto stepsPerTurn = 14;
    auto steps = std::max(1, options.turns) * stepsPerTurn;
    auto last = line.size() - 1;
    auto across = Vec3 {0.f, 0.f, 1.f};
    auto wire = Vector<Vec3> {};

    // The ends run straight into the plugs, along the line's middle; the turns
    // start slowly from there.
    constexpr auto straight = 0.06f;
    auto turned = [](float along)
    {
        auto fromStart = [](float x)
        { return x < straight ? 0.5f * x * x / straight : x - 0.5f * straight; };
        auto whole = 1.f - straight;
        return along < 0.5f ? fromStart(along) / whole
                            : 1.f - fromStart(1.f - along) / whole;
    };

    for (int i = 0; i <= steps; ++i)
    {
        auto along = static_cast<float>(i) / static_cast<float>(steps);
        auto place = along * static_cast<float>(last);
        auto index = std::min(static_cast<int>(place), last - 1);
        auto part = place - static_cast<float>(index);
        auto middle = line[index] + (line[index + 1] - line[index]) * part;
        auto tangent = normalize(line[index + 1] - line[index]);
        across = normalize(across - tangent * dot(across, tangent));

        auto fromEnd = std::min(1.f, std::min(along, 1.f - along) / straight);
        auto width = options.coilRadius * fromEnd * fromEnd * (3.f - 2.f * fromEnd);
        auto angle = 2.f * pi * static_cast<float>(options.turns) * turned(along);
        wire.add(middle + across * (width * std::cos(angle))
                 + cross(tangent, across) * (width * std::sin(angle)));
    }

    return wire;
}
} // namespace

Quat pointYAlong(const Vec3& direction)
{
    auto to = normalize(direction);

    if (to.y > 0.99999f)
        return {};

    if (to.y < -0.99999f)
        return turnX(180.f);

    return Quat::fromAxisAngle(normalize(cross(Vec3 {0.f, 1.f, 0.f}, to)),
                               std::acos(to.y));
}

CableParts addCable(StageBuilder& builder,
                    const CableEnd& from,
                    const CableEnd& to,
                    const CableOptions& options)
{
    auto start = resolved(from, to.position);
    auto finish = resolved(to, from.position);
    auto path = pathBetween(exitOf(start), exitOf(finish), options);
    auto mesh = sweep(path, options.radius, {.smooth = false, .around = 10});
    return assemble(builder, start, finish, options, std::move(mesh), std::move(path));
}

CableParts addCoiledCable(StageBuilder& builder,
                          const CableEnd& from,
                          const CableEnd& to,
                          const CoiledCableOptions& options)
{
    auto start = resolved(from, to.position);
    auto finish = resolved(to, from.position);
    auto a = exitOf(start);
    auto b = exitOf(finish);

    // A bezier's middle is three quarters of the way to its inner points.
    auto pull = down * (options.sag / 0.75f);
    auto lead = 0.2f * length(b.position - a.position);
    auto line = bezier(a.position,
                       a.position + a.direction * lead + pull,
                       b.position + b.direction * lead + pull,
                       b.position,
                       96);
    keepAbove(line, options.floor + options.coilRadius + options.radius);

    auto path = coilsAround(line, options);
    auto mesh = sweep(path, options.radius, {.smooth = false, .around = 8});
    return assemble(builder, start, finish, options, std::move(mesh), std::move(path));
}

Vector<Vec3> cableLoops(const Vec3& centre,
                        float radius,
                        float turns,
                        float startDegrees,
                        float cableRadius)
{
    auto points = Vector<Vec3> {};
    auto count = std::max(2, static_cast<int>(std::ceil(turns * 9.f)));

    for (int i = 0; i <= count; ++i)
    {
        auto turn = turns * static_cast<float>(i) / static_cast<float>(count);
        auto angle = startDegrees * pi / 180.f + 2.f * pi * turn;

        // Each time around lies elsewhere, and over the one before.
        auto width = radius * (1.f + 0.14f * std::sin(2.1f * turn + 0.7f)
                               + 0.05f * std::sin(5.3f * turn));
        auto drift = Vec3 {0.16f * radius * std::sin(1.9f * turn),
                           0.f,
                           0.14f * radius * std::cos(2.6f * turn)};
        auto height = cableRadius * (1.f + 1.6f * std::floor(turn));
        points.add(centre + drift
                   + Vec3 {width * std::cos(angle), height, width * std::sin(angle)});
    }

    return points;
}
} // namespace Avenger::Props
