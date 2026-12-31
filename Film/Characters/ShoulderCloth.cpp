#include "Film/Characters/ShoulderCloth.h"

#include "Film/Characters/Lighten.h"

#include <algorithm>
#include <cmath>
#include <numbers>
#include <vector>

namespace Avenger::Characters
{
namespace
{
using EACPModels::Vertex;

// The opening in the chest: an oval in angle and height on the torso's stack.
constexpr auto openingY = 1.363f;
constexpr auto openingHeight = 0.062f;
constexpr auto openingWidth = 34.f;

// How far the cloth lies on the chest around the opening, as a factor of it.
constexpr auto overlap = 1.24f;

// The same on the sleeve, and where it leaves the sleeve's surface.
constexpr auto sleeveLow = -0.066f;
constexpr auto sleeveHigh = -0.05f;

// Over what it lies on, and under it at its very edge.
constexpr auto lift = 0.0006f;

constexpr auto columns = 72;
constexpr auto sleeveRows = 3;
constexpr auto freeRows = 16;
constexpr auto chestRows = 5;

// Sleeve and chest are knitted in different directions, and sewn here.
constexpr auto seamRow = sleeveRows + 9;

// Traced light sees a skin as it is built and not as it is posed, and a shirt
// that stays behind when the arm goes would darken the one that is drawn. So it
// is built as a speck inside the chest, which its joints blow up again.
constexpr auto speck = 0.05f;

float smoothStep(float from, float to, float value)
{
    auto share = std::clamp((value - from) / (to - from), 0.f, 1.f);
    return share * share * (3.f - 2.f * share);
}

float radians(float degrees)
{
    return degrees * std::numbers::pi_v<float> / 180.f;
}

// Where the left arm hangs from, from the chest's joint.
Vec3 armOf(const BodySkeleton& skeleton)
{
    return skeleton.bindOf(Joint::LeftCollar).translation
           + skeleton.bindOf(Joint::LeftUpperArm).translation;
}

// One line of the cloth, from the sleeve up and over onto the chest. Everything
// is on the left; the right one is mirrored when it is done.
class Line
{
public:
    Line(const ShoulderCloth& clothToUse, Side side, float angleToUse)
        : cloth(clothToUse)
        , sign(signOf(side))
        , angle(angleToUse)
        , arm(armOf(clothToUse.skeleton))
    {
        start = onSleeve(sleeveHigh);
        end = onChest(1.f);
        startWay = normalize(start.position - onSleeve(sleeveHigh - 0.005f).position);
        auto inside = onChest(0.93f);
        endWay = normalize(end.position - inside.position);
        auto across = end.uv - inside.uv;
        uvWay = across / std::max(std::hypot(across.x, across.y), 1e-6f);

        auto top = std::max(0.f, std::sin(radians(angle)));
        reach = length(end.position - start.position) * (1.2f + 0.3f * top);
    }

    // Row 0 is on the sleeve; rows beyond either end go on along the surface.
    SurfacePoint at(int row) const
    {
        if (row <= sleeveRows)
            return onSleeve(std::lerp(sleeveLow,
                                      sleeveHigh,
                                      static_cast<float>(row)
                                          / static_cast<float>(sleeveRows)));

        if (row >= sleeveRows + freeRows)
            return onChest(std::lerp(
                1.f,
                overlap,
                static_cast<float>(row - sleeveRows - freeRows)
                    / static_cast<float>(chestRows)));

        auto t = shareOf(row);
        auto t2 = t * t;
        auto t3 = t2 * t;
        auto point = SurfacePoint {};
        point.position = start.position * (2.f * t3 - 3.f * t2 + 1.f)
                         + startWay * (reach * (t3 - 2.f * t2 + t))
                         + end.position * (3.f * t2 - 2.f * t3)
                         + endWay * (reach * (t3 - t2));
        point.shade = std::lerp(start.shade, 1.f, smoothStep(0.f, 0.4f, t))
                      * std::lerp(1.f, end.shade, smoothStep(0.6f, 1.f, t));
        return point;
    }

    static float shareOf(int row)
    {
        return std::clamp(static_cast<float>(row - sleeveRows)
                              / static_cast<float>(freeRows),
                          0.f,
                          1.f);
    }

    // `way` is the length of the line from where it leaves the sleeve, or up to
    // where it meets the chest.
    Vec2 sleeveUv(float way) const { return {start.uv.x, start.uv.y + way}; }

    // Off the chest it is slowed down, or the lines would meet in the middle of
    // the opening.
    Vec2 chestUv(float way) const
    {
        return end.uv - uvWay * (way > 0.f ? 0.6f * way : way);
    }

private:
    SurfacePoint onSleeve(float y) const
    {
        auto point = pointOn(cloth.sleeve, angle, y);
        point.position = point.position + arm;
        return point;
    }

    SurfacePoint onChest(float share) const
    {
        auto turn = radians(angle);
        auto around = 90.f - share * openingWidth * std::cos(turn);
        auto y = openingY + share * openingHeight * std::sin(turn);
        auto point = pointOn(cloth.torso, sign * around, y);
        point.position.x *= sign;
        point.uv.x *= sign;
        return point;
    }

    const ShoulderCloth& cloth;
    float sign = 1.f;
    float angle = 0.f;
    Vec3 arm;
    SurfacePoint start, end;
    Vec3 startWay, endWay;
    Vec2 uvWay;
    float reach = 0.f;
};

float liftAt(int row)
{
    constexpr auto last = sleeveRows + freeRows + chestRows;

    if (row == 0 || row == last)
        return -lift;

    return row == last - 1 ? 0.5f * lift : lift;
}

// Of the chest, the collar and the arm.
void weigh(Vertex& vertex, int row)
{
    auto t = Line::shareOf(row);
    auto arm = 1.f - smoothStep(0.05f, 0.85f, t);
    auto collar = (1.f - arm) * (1.f - smoothStep(0.4f, 1.f, t));
    vertex.joints[0] = 0;
    vertex.joints[1] = 1;
    vertex.joints[2] = 2;
    vertex.joints[3] = 0;
    vertex.weights = {1.f - arm - collar, collar, arm, 0.f};
}

Primitive clothFor(const ShoulderCloth& cloth, Side side)
{
    constexpr auto rows = sleeveRows + freeRows + chestRows + 1;
    auto lines = std::vector<Line> {};

    for (int column = 0; column < columns; ++column)
        lines.emplace_back(cloth,
                           side,
                           360.f * static_cast<float>(column)
                                   / static_cast<float>(columns)
                               - 180.f);

    auto wrap = [](int column) { return (column + columns) % columns; };
    auto points = std::vector<std::vector<SurfacePoint>> {};

    // With one row more at either end, for the normals.
    for (const auto& line: lines)
    {
        auto& strip = points.emplace_back();

        for (int row = -1; row <= rows; ++row)
            strip.push_back(line.at(row));
    }

    auto positionAt = [&](int column, int row) -> const Vec3&
    {
        return points[static_cast<std::size_t>(wrap(column))]
                     [static_cast<std::size_t>(row + 1)]
                         .position;
    };

    auto mesh = Primitive {};
    auto stride = columns + 1;

    auto addRow = [&](int row, bool isSleeve)
    {
        for (int column = 0; column <= columns; ++column)
        {
            const auto& line = lines[static_cast<std::size_t>(wrap(column))];
            const auto& point = points[static_cast<std::size_t>(wrap(column))]
                                      [static_cast<std::size_t>(row + 1)];
            auto along = positionAt(column + 1, row) - positionAt(column - 1, row);
            auto up = positionAt(column, row + 1) - positionAt(column, row - 1);
            auto normal = cross(along, up);
            auto size = length(normal);

            // Along the line from the edge whose texture this row goes on with,
            // negative where it still lies on that part.
            auto from = isSleeve ? sleeveRows : row;
            auto to = isSleeve ? row : sleeveRows + freeRows;
            auto way = 0.f;

            for (int step = std::min(from, to); step < std::max(from, to); ++step)
                way += length(positionAt(column, step + 1) - positionAt(column, step));

            if (to < from)
                way = -way;

            auto vertex = Vertex {};
            vertex.normal = size > 1e-12f ? normal / size : Vec3 {0.f, 1.f, 0.f};
            vertex.position = point.position + vertex.normal * liftAt(row);
            vertex.uv0 = isSleeve ? line.sleeveUv(way) : line.chestUv(way);
            vertex.colour = {point.shade, point.shade, point.shade, 1.f};

            // The texture's own seam, where the line comes round again.
            if (isSleeve && column == columns)
                vertex.uv0.x = 2.f * lines[columns / 2].sleeveUv(0.f).x;

            weigh(vertex, row);
            mesh.vertices.add(vertex);
        }
    };

    auto addTriangles = [&](int row)
    {
        for (int column = 0; column < columns; ++column)
        {
            auto low = row * stride + column;
            auto high = low + stride;

            for (auto corner: {low, low + 1, high + 1, low, high + 1, high})
                mesh.indices.add(static_cast<std::uint32_t>(corner));
        }
    };

    for (int row = 0; row < rows; ++row)
    {
        addRow(row, row <= seamRow);

        if (row == seamRow)
            addRow(row, false);
    }

    for (int row = 0; row < rows; ++row)
        if (row != seamRow)
            addTriangles(row);

    mesh.bounds = Shapes::boundsOf(mesh);
    return lightened(Shapes::withTangents(std::move(mesh)), 0.4f);
}
} // namespace

bool ShoulderCloth::isOpening(float angle, float y)
{
    auto across = (std::abs(std::remainder(angle, 360.f)) - 90.f) / openingWidth;
    auto up = (y - openingY) / openingHeight;
    return across * across + up * up < 1.f;
}

void addShoulderCloth(StageBuilder& builder,
                      const ShoulderCloth& cloth,
                      Side side,
                      const PerJoint<NodeHandle>& joints,
                      MaterialHandle material)
{
    auto mesh = clothFor(cloth, side);

    if (side == Side::Right)
        mesh = Shapes::mirrored(mesh, Shapes::Axis::X);

    auto middle = Vec3 {0.f, 0.04f * cloth.skeleton.scale, 0.f};

    for (auto& vertex: mesh.vertices)
        vertex.position = (vertex.position - middle) * speck;

    mesh.bounds = Shapes::boundsOf(mesh);

    auto name = std::string {side == Side::Left ? "Left" : "Right"} + "ShirtShoulder";
    auto chest = joints[indexOf(Joint::Chest)];
    auto node = builder.add(name, std::move(mesh), material, {}, chest);

    auto collar = on(side, Joint::LeftCollar);
    auto arm = on(side, Joint::LeftUpperArm);
    auto collarPlace = cloth.skeleton.bindOf(collar).translation;
    auto armPlace = collarPlace + cloth.skeleton.bindOf(arm).translation;

    auto skin = EACPModels::Skin {};
    skin.name = name;

    auto addJoint = [&](Joint joint, const Vec3& place)
    {
        skin.joints.add(joints[indexOf(joint)].index);
        skin.inverseBindMatrices.add(Mat4::translation(middle - place)
                                     * Mat4::scale(1.f / speck));
    };

    addJoint(Joint::Chest, {});
    addJoint(collar, collarPlace);
    addJoint(arm, armPlace);

    auto& model = builder.getModel();
    model.nodes[node.index].skinIndex = model.skins.size();
    model.skins.add(std::move(skin));
}
} // namespace Avenger::Characters
