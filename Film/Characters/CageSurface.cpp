#include "Film/Characters/CageSurface.h"

#include "Film/Characters/CageFace.h"
#include "Film/Characters/CageShapes.h"
#include "Film/Kit/Materials/FloatImage.h"
#include "Film/Kit/Shapes/MeshOps.h"

#include <algorithm>
#include <cmath>
#include <numbers>
#include <utility>

namespace Avenger::Characters
{
namespace
{
constexpr auto toDegrees = 180.f / std::numbers::pi_v<float>;

// HeadSurface's lines in millimetres.
constexpr auto jawLine = HeadSurface::jawLine * 1000.f;
constexpr auto mouthLine = HeadSurface::mouthLine * 1000.f;
constexpr auto eyeLine = HeadSurface::eyeLine * 1000.f;
constexpr auto domeStart = HeadSurface::domeStart * 1000.f;

// How much of the disc `under` takes, from 0 to 1.
constexpr auto underWidth = 50.f;

constexpr auto cellSize = 4.f;
constexpr auto cellsAcross = 172;

int cellOf(float value)
{
    return std::clamp(
        static_cast<int>(std::floor(value / cellSize)) + cellsAcross / 2, 0, cellsAcross - 1);
}

float turnOf(const Vec3& point)
{
    return std::atan2(point.x, point.z) * toDegrees;
}

// On the face a spot goes by x, as HeadSurface::spotAt has it: the nose's depth
// must not push its sides together.
float azimuthOf(const HeadSurface& egg, const Vec3& point)
{
    auto turn = turnOf(point);
    auto share = smoothStep(60.f, 40.f, std::abs(turn)) * smoothStep(domeStart, 88.f, point.y);

    if (share <= 0.f)
        return turn;

    auto height = std::max(point.y, jawLine) * 0.001f;
    return turn + (egg.spotAt(point.x * 0.001f, height).azimuth - turn) * share;
}

// A spot's height on the dome, by the angle: near the crown it hardly changes
// with the height in space. In millimetres.
float domeHeightOf(const HeadSurface& egg, const Vec3& point, float azimuth)
{
    auto share = 0.5f + 0.5f * std::cos(azimuth / toDegrees);
    auto reach = 100.f - 11.f * share;
    auto top = egg.domeHeight(90.f) * 1000.f;
    auto up = std::atan2((point.y - domeStart) / (top - domeStart),
                         std::hypot(point.x, point.z) / reach);
    return egg.domeHeight(up * toDegrees) * 1000.f;
}

Vec3 facing(const Vector<Vec3>& points, int a, int b, int c)
{
    return cross(points[b] - points[a], points[c] - points[a]);
}

float crossed(const Vec2& a, const Vec2& b)
{
    return a.x * b.y - a.y * b.x;
}

// The nearest place within a flat triangle, as shares of its corners.
Vec3 nearestShares(const Vec2& point, const Vec2 (&corner)[3], float& distance)
{
    auto area = crossed(corner[1] - corner[0], corner[2] - corner[0]);

    if (std::abs(area) > 1e-9f)
    {
        auto v = crossed(point - corner[0], corner[2] - corner[0]) / area;
        auto w = crossed(corner[1] - corner[0], point - corner[0]) / area;

        if (v >= -1e-4f && w >= -1e-4f && v + w <= 1.0001f)
        {
            distance = 0.f;
            return {1.f - v - w, v, w};
        }
    }

    auto best = Vec3 {1.f, 0.f, 0.f};
    distance = 1e9f;

    for (auto from: {0, 1, 2})
    {
        auto to = (from + 1) % 3;
        auto edge = corner[to] - corner[from];
        auto away = point - corner[from];
        auto size = std::max(edge.x * edge.x + edge.y * edge.y, 1e-9f);
        auto along = std::clamp((away.x * edge.x + away.y * edge.y) / size, 0.f, 1.f);
        auto far = std::hypot(away.x - edge.x * along, away.y - edge.y * along);

        if (far < distance)
        {
            distance = far;
            float shares[3] = {0.f, 0.f, 0.f};
            shares[from] = 1.f - along;
            shares[to] = along;
            best = {shares[0], shares[1], shares[2]};
        }
    }

    return best;
}

// Each point drawn towards the mean of its neighbours, by its share (0 to 1).
void smoothed(Vector<Vec3>& points,
              const Vector<Vector<int>>& faces,
              const Vector<float>& shares,
              int passes)
{
    for (int pass = 0; pass < passes; ++pass)
    {
        auto sums = Vector<Vec3> {};
        auto counts = Vector<int> {};
        sums.resize(points.size());
        counts.resize(points.size(), 0);

        for (const auto& face: faces)
            for (int i = 0; i < face.size(); ++i)
            {
                auto next = face[(i + 1) % face.size()];
                sums[face[i]] += points[next];
                sums[next] += points[face[i]];
                ++counts[face[i]];
                ++counts[next];
            }

        for (int i = 0; i < points.size(); ++i)
            if (shares[i] > 0.f && counts[i] > 0)
                points[i] =
                    lerp(points[i], sums[i] / static_cast<float>(counts[i]), 0.5f * shares[i]);
    }
}

// The lids clear the cornea, which stands out by 0.7 mm wherever it looks.
Vec3 offTheEye(const Vec3& point, const Vec3& eye, float radius)
{
    auto centre = Vec3 {point.x < 0.f ? -eye.x : eye.x, eye.y, eye.z};
    auto away = point - centre;
    auto far = length(away);

    if (point.z < 40.f || far >= radius + 0.95f || std::hypot(away.x, away.y) > radius)
        return point;

    return centre + away * ((radius + 0.95f) / far);
}

// His proportions, measured in the footage: a longer chin, narrower cheeks and
// nose, and the jaw's corners kept.
Vec3 proportioned(Vec3 point)
{
    auto wide = std::abs(point.x);

    // Behind it the jaw goes into the neck, which is as wide as before.
    auto front = smoothStep(2.f, 42.f, point.z);

    auto cheeks = 0.09f * smoothStep(48.f, 68.f, wide) * smoothStep(108.f, 78.f, point.y);
    auto low = smoothStep(48.f, -10.f, point.y) * (1.f - 0.6f * smoothStep(-8.f, -34.f, point.y))
               * smoothStep(15.f, 62.f, point.z);
    auto nose = 0.13f * smoothStep(34.f, 17.f, wide) * smoothStep(82.f, 94.f, point.z)
                * smoothStep(8.f, 18.f, point.y) * smoothStep(56.f, 36.f, point.y);
    cheeks *= smoothStep(-22.f, 24.f, point.y);
    point.x *= 1.f - cheeks * front - 0.07f * low * smoothStep(20.f, 50.f, wide) - nose;

    // The mouth keeps its shape, for the teeth are rigid.
    auto down = CageSurface::mouthDrop * 1000.f * smoothStep(22.f, 5.f, point.y)
                + 9.5f * smoothStep(-12.f, -46.f, point.y);
    point.y -= down * smoothStep(5.f, 50.f, point.z);
    return point;
}

// The opening of the eye is smaller than the cage's: a factor, 1 away from it.
float eyeSizeAt(const Vec3& point, const Vec3& eye)
{
    auto far = std::hypot(std::abs(point.x) - eye.x, point.y - eye.y);
    return point.z < 40.f ? 1.f : 1.f - 0.15f * smoothStep(26.f, 15.f, far);
}

// The ball is left as it is, and the skin keeps its height over it.
Vec3 smallerEye(const Vec3& point, const Vec3& eye, float radius)
{
    if (point.z < 40.f)
        return point;

    auto centre = Vec3 {point.x < 0.f ? -eye.x : eye.x, eye.y, eye.z};
    auto away = point - centre;
    auto far = std::hypot(away.x, away.y);
    auto size = eyeSizeAt(point, eye);
    auto depth = [ball = radius + 1.1f](float across)
    { return std::max(std::sqrt(std::max(ball * ball - across * across, 0.f)), ball - 6.f); };

    return centre
           + Vec3 {away.x * size, away.y * size, away.z + depth(far * size) - depth(far)};
}

// Small corrections of the cage's skin that leave the cage, and so the tables of
// expressions made for it, as they are. The result is how far each point was
// pushed off the eye; `open` gets the points as they were before smallerEye().
Vector<Vec3> refine(CageSkin& skin, const HeadSurface& egg, Vector<Vec3>& open)
{
    auto eye = egg.eyeCentre(0) * 1000.f;
    auto radius = egg.eyeRadius() * 1000.f;
    auto corners = Vector<float> {};

    for (int i = 0; i < skin.points.size(); ++i)
    {
        auto& point = skin.points[i];
        const auto& label = skin.labels[i];
        point = proportioned(point);

        // The skin beyond the eye's outer corner, where the fold's end stood up.
        auto outwards = std::abs(point.x) - eye.x;
        auto far = std::hypot(outwards - 18.f, point.y - eye.y);
        corners.add(point.z > 40.f && label.ring > 0.f
                        ? smoothStep(10.f, 4.f, far) * smoothStep(14.f, 16.f, outwards)
                        : 0.f);
    }

    smoothed(skin.points, skin.faces, corners, 16);
    open = skin.points;

    auto pushes = Vector<Vec3> {};

    for (int i = 0; i < skin.points.size(); ++i)
    {
        auto before = smallerEye(open[i], eye, radius);
        skin.points[i] = before;

        if (skin.labels[i].ring >= 0.f)
            skin.points[i] = offTheEye(before, eye, radius);

        pushes.add(skin.points[i] - before);
    }

    return pushes;
}

// The moves are the same for every head: his cage has one form, but for the eyes.
std::shared_ptr<const CageShapes> movesFor(const HeadSurface& egg)
{
    struct Known
    {
        Vec3 eye;
        float radius = 0.f;
        std::shared_ptr<const CageShapes> shapes;
    };

    static auto lock = std::mutex {};
    static auto all = std::vector<Known> {};
    auto guard = std::scoped_lock {lock};
    auto eye = egg.eyeCentre(0);

    for (const auto& known: all)
        if (length((known.eye - eye) * 1000.f) < 1e-3f && known.radius == egg.eyeRadius())
            return known.shapes;

    all.push_back({eye, egg.eyeRadius(), std::make_shared<const CageShapes>(egg)});
    return all.back().shapes;
}

Vec3 colourOf(const Vec3& tag, const CageLabel& label)
{
    auto white = Vec3 {1.f, 1.f, 1.f};

    if (label.hole > 1.99f && label.hole < 2.01f)
        return label.ring < 0.f ? Vec3 {1.6f, 1.1f, 1.f} : white;

    auto inside = label.hole < 1.01f ? smoothStep(0.1f, 0.9f, tag.y) : 0.f;
    auto colour = lerp(white, Vec3 {0.62f, 0.42f, 0.42f}, inside);

    if (label.hole < 1.01f)
        colour = colour * std::pow(0.4f, std::max(-label.ring, 0.f));

    return lerp(colour, Vec3 {0.10f, 0.045f, 0.04f}, std::clamp(tag.z, 0.f, 1.f));
}

float mouthDepth(const CageLabel& label)
{
    return std::abs(label.hole - static_cast<float>(CageLabel::Mouth)) < 0.01f
               ? std::max(-label.ring, 0.f)
               : 0.f;
}
} // namespace

void CageSurface::Curve::sort()
{
    std::sort(points.begin(), points.end(), [](const Vec2& a, const Vec2& b) { return a.x < b.x; });
}

float CageSurface::Curve::at(float x) const
{
    if (points.empty())
        return 0.f;

    if (x <= points[0].x)
        return points[0].y;

    for (int i = 1; i < points.size(); ++i)
        if (x <= points[i].x)
        {
            auto from = points[i - 1];
            auto width = std::max(points[i].x - from.x, 1e-6f);
            return from.y + (points[i].y - from.y) * (x - from.x) / width;
        }

    return points[points.size() - 1].y;
}

CageSurface::CageSurface(const HeadSurface& egg)
    : moves(movesFor(egg))
    , eye(egg.eyeCentre(0) * 1000.f)
    , eyeRadius(egg.eyeRadius() * 1000.f)
    , top(egg.domeHeight(90.f) * 1000.f)
{
    auto skin = makeCageSkin(egg);
    lidPushes = refine(skin, egg, open);

    for (int i = 0; i < skin.points.size(); ++i)
        if (auto place = skin.points[i];
            skin.labels[i].ring >= 0.f && place.z > 40.f
            && std::hypot(std::abs(place.x) - eye.x, place.y - eye.y) < eyeRadius + 6.f)
            lids.add(i);

    giveSpots(egg, skin);
    settle(skin);
    addNeck(skin);
    addMesh(skin);
    addCells();
}

void CageSurface::giveSpots(const HeadSurface& egg, const CageSkin& skin)
{
    auto isRim = [](const CageLabel& label, int hole)
    { return label.hole == static_cast<float>(hole) && label.ring == 0.f; };

    // The jaw's edge rises towards the ears; a spot's height does not.
    auto jaw = Curve {};

    for (int i = 0; i < skin.points.size(); ++i)
        if (skin.labels[i].under == 0.f)
        {
            auto turn = turnOf(skin.points[i]);
            jaw.add(turn, skin.points[i].y);

            if (turn > 179.9f)
                jaw.add(-180.f, skin.points[i].y);
        }

    jaw.sort();

    for (int i = 0; i < skin.points.size(); ++i)
    {
        const auto& point = skin.points[i];
        auto spot = SkinSpot {.azimuth = azimuthOf(egg, point)};
        auto height = point.y;

        if (point.y > domeStart)
            height = domeHeightOf(egg, point, spot.azimuth);
        else if (skin.labels[i].under >= 0.f)
        {
            height = jawLine;
            spot.azimuth = turnOf(point);
            spot.under = skin.labels[i].under;
        }
        else
        {
            auto turn = turnOf(point);
            auto rise = jaw.at(turn) - jawLine;
            auto start = -10.f + 44.f * smoothStep(14.f, 60.f, std::abs(turn));
            auto low = jawLine;
            auto high = domeStart + 1.f;

            for (int step = 0; step < 24; ++step)
            {
                auto middle = 0.5f * (low + high);
                auto y = middle + rise * smoothStep(start, jawLine, middle);
                (y < point.y ? low : high) = middle;
            }

            height = 0.5f * (low + high);
        }

        heights.add(height);
        spots.add(spot);
    }

    // The lips' line and the lids' edges, upper and lower; the latter from the
    // eye's middle outwards.
    Curve meeting[2], lids[2];
    auto eyeX = egg.eyeCentre(0).x * 1000.f;

    for (int i = 0; i < skin.points.size(); ++i)
    {
        const auto& label = skin.labels[i];
        const auto& point = skin.points[i];

        for (auto lower: {0, 1})
        {
            if (lower == 0 ? label.upper < 0.f : label.upper > 0.f)
                continue;

            if (isRim(label, CageLabel::Mouth))
            {
                meeting[lower].add(point.x, heights[i]);
                halfMouth = std::max(halfMouth, std::abs(point.x));
            }

            if (isRim(label, CageLabel::Eye) && point.x > 0.f)
                lids[lower].add(point.x - eyeX, heights[i] - eyeLine);
        }
    }

    for (auto lower: {0, 1})
    {
        meeting[lower].sort();
        lids[lower].sort();
    }

    auto scale = egg.getShape().eyes;

    for (int i = 0; i < skin.points.size(); ++i)
    {
        const auto& point = skin.points[i];
        const auto& label = skin.labels[i];
        auto height = heights[i];

        if (point.z > 40.f && std::abs(height - mouthLine) < 25.f)
        {
            auto high = meeting[0].at(point.x);
            auto low = meeting[1].at(point.x);
            auto isLip = label.hole == static_cast<float>(CageLabel::Mouth) && label.upper != 0.f;
            auto isUpper = isLip ? label.upper > 0.f : height > 0.5f * (high + low);
            auto line = isUpper ? high : low;
            auto beside = smoothStep(8.f, 0.f, std::abs(point.x) - halfMouth);
            height += (mouthLine - line) * beside * smoothStep(10.f, 0.f, std::abs(height - line));
        }

        if (auto dy = height - eyeLine; point.z > 40.f && std::abs(dy) < 14.f)
        {
            auto outwards = std::abs(point.x) - eyeX;
            const auto& rim = lids[0].points;
            auto beyond = std::max(rim[0].x - outwards, outwards - rim[rim.size() - 1].x);
            auto near = smoothStep(6.f, 0.f, beyond);
            auto high = lids[0].at(outwards) * near;
            auto low = lids[1].at(outwards) * near;
            auto isLid = label.hole == static_cast<float>(CageLabel::Eye) && label.upper != 0.f;
            auto isUpper = isLid ? label.upper > 0.f : dy > 0.5f * (high + low);

            // As far as the lids reach on HeadSurface.
            auto end = scale * (isUpper ? 11.8f : -10.8f);
            auto edge = isUpper ? high : low;

            if (std::abs(dy) < std::abs(end))
                height = eyeLine + end * (dy - edge) / (end - edge);
        }

        if (label.ring <= 0.f && label.hole == static_cast<float>(CageLabel::Mouth))
            height = mouthLine;

        if (label.ring <= 0.f && label.hole == static_cast<float>(CageLabel::Eye))
            height = eyeLine;

        spots[i].height = height * 0.001f;
        spots[i].isUpper = label.upper >= 0.f;

        if (label.ring == 0.5f && label.hole == static_cast<float>(CageLabel::Mouth))
            for (auto lower: {0, 1})
                if (lower == 0 ? label.upper >= 0.f : label.upper <= 0.f)
                    lips[lower].add(point.x, height - mouthLine);
    }

    for (auto& curve: lips)
        curve.sort();
}

void CageSurface::settle(const CageSkin& skin)
{
    rest = skin.points;

    // The underside of the jaw, from just above its edge.
    auto shares = Vector<float> {};

    for (const auto& label: skin.labels)
        shares.add(label.under > 0.99f ? 0.f : smoothStep(-0.6f, 0.1f, label.under));

    smoothed(rest, skin.faces, shares, 14);

    // Behind the jaw and at the nape the skin goes into the neck, whose own is
    // about as far out as the cage: neither may run along the other.
    for (auto& point: rest)
    {
        auto share = smoothStep(42.f, 5.f, point.z) * smoothStep(12.f, -30.f, point.y);
        auto reach = std::hypot(point.x, point.z + 2.f);
        auto closer = reach > 43.f ? 1.f + (43.f / reach - 1.f) * share : 1.f;
        point.x *= closer;
        point.z = (point.z + 2.f) * closer - 2.f;
    }
}

float CageSurface::neckShare(const Vec3& point)
{
    return smoothStep(0.050f, 0.012f, point.z) * smoothStep(0.012f, -0.018f, point.y);
}

Vec3 CageSurface::neckNormal(const Vec3& point)
{
    auto out = std::max(std::hypot(point.x, point.z + 0.002f), 1e-4f);
    return {point.x / out, 0.f, (point.z + 0.002f) / out};
}

void CageSurface::addNeck(const CageSkin& skin)
{
    // A plug that gets narrower, as HeadSurface's: a nod shows no gap, and a head
    // thrown back does not swing it out through the throat.
    auto above = skin.neckLoop;

    for (auto share: {0.5f, 1.f})
    {
        auto below = Vector<int> {};

        for (auto source: skin.neckLoop)
        {
            auto point = rest[source];
            auto end = Vec3 {point.x * 0.45f, -71.f, point.z * 0.45f};
            auto spot = spots[source];
            spot.under = 1.f + share;
            below.add(rest.size());
            rest.add(lerp(point, end, share));
            spots.add(spot);
            heights.add(jawLine);
        }

        for (int i = 0; i < above.size(); ++i)
        {
            auto next = (i + 1) % above.size();
            auto face = Vector<int> {};

            for (auto corner: {above[next], above[i], below[i], below[next]})
                face.add(corner);

            neckFaces.add(face);
        }

        above = below;
    }
}

void CageSurface::addMesh(const CageSkin& skin)
{
    for (int i = 0; i < rest.size(); ++i)
    {
        auto isCage = i < skin.points.size();
        auto along = spots[i].under > 0.f ? 0.001f * jawLine - 0.05f * spots[i].under
                                          : 0.001f * heights[i];
        corners.add({.spot = spots[i],
                     .grain = {0.085f * spots[i].azimuth / toDegrees, along},
                     .colour = isCage ? colourOf(skin.tags[i], skin.labels[i]) : Vec3 {1.f, 1.f, 1.f},
                     .twin = i,
                     .neck = neckShare(rest[i] * 0.001f),
                     .depth = isCage ? mouthDepth(skin.labels[i]) : 0.f});
        sources.add(i);
    }

    // Straight behind, the paint starts on the right and ends on the left.
    auto others = Vector<int> {};
    others.resize(rest.size(), -1);
    normals.resize(rest.size());

    auto onTheRight = [&](int point)
    {
        if (spots[point].azimuth < 179.9f && spots[point].azimuth > -179.9f)
            return point;

        if (others[point] < 0)
        {
            others[point] = corners.size();
            auto corner = corners[point];
            corner.spot.azimuth = -180.f;
            corner.grain.x = -0.085f * std::numbers::pi_v<float>;
            corner.twin = point;
            corners.add(corner);
            sources.add(point);
            corners[point].spot.azimuth = 180.f;
            corners[point].grain.x = 0.085f * std::numbers::pi_v<float>;
            corners[point].twin = others[point];
        }

        return others[point];
    };

    auto addFace = [&](const Vector<int>& face, int region)
    {
        auto middle = 0.f;
        auto isInside = false;

        for (auto point: face)
        {
            middle += rest[point].x;
            isInside = isInside || (point < skin.points.size() && skin.labels[point].ring < 0.f);
        }

        for (int first = 1; first + 1 < face.size(); ++first)
        {
            auto triangle = Triangle {face[0], face[first], face[first + 1]};
            auto across = facing(rest, triangle[0], triangle[1], triangle[2]);

            for (auto point: triangle)
                normals[point] += across;

            if (!isInside)
                skinTriangles.add(triangle);

            if (middle < 0.f)
                for (auto& point: triangle)
                    point = onTheRight(point);

            triangles.add(triangle);
            regions.add(region);
        }
    };

    for (int i = 0; i < skin.faces.size(); ++i)
        addFace(skin.faces[i], skin.regions[i]);

    for (const auto& face: neckFaces)
        addFace(face, 0);

    for (auto& normal: normals)
        normal = normalize(normal);
}

Vec2 CageSurface::flat(const SkinSpot& spot) const
{
    auto out = std::max(top - spot.height * 1000.f, 0.f) + underWidth * spot.under;
    return {out * std::sin(spot.azimuth / toDegrees), out * std::cos(spot.azimuth / toDegrees)};
}

void CageSurface::addCells()
{
    for (const auto& spot: spots)
        flats.add(flat(spot));

    cells.resize(cellsAcross * cellsAcross);

    for (int i = 0; i < skinTriangles.size(); ++i)
    {
        auto low = Vec2 {1e9f, 1e9f};
        auto high = Vec2 {-1e9f, -1e9f};

        for (auto point: skinTriangles[i])
        {
            low = {std::min(low.x, flats[point].x), std::min(low.y, flats[point].y)};
            high = {std::max(high.x, flats[point].x), std::max(high.y, flats[point].y)};
        }

        for (int y = cellOf(low.y); y <= cellOf(high.y); ++y)
            for (int x = cellOf(low.x); x <= cellOf(high.x); ++x)
                cells[y * cellsAcross + x].add(i);
    }
}

CageSurface::Place CageSurface::find(const SkinSpot& spot) const
{
    // Off the line between two lips or lids, to the side that is asked for:
    // straight edges between points on it stray that far.
    constexpr auto aside = 0.02f;
    auto wanted = spot;

    for (auto line: {HeadSurface::mouthLine, HeadSurface::eyeLine})
        if (std::abs(spot.height - line) < 1e-6f)
            wanted.height += 0.001f * (spot.isUpper ? aside : -aside);

    auto place = flat(wanted);
    auto best = Place {{0, 0, 0}, {1.f, 0.f, 0.f}};
    auto nearest = 1e9f;
    auto outermost = -1.f;

    for (int reach = 0; reach <= 32; reach = std::max(1, 2 * reach))
    {
        for (int y = cellOf(place.y - reach * cellSize); y <= cellOf(place.y + reach * cellSize); ++y)
            for (int x = cellOf(place.x - reach * cellSize); x <= cellOf(place.x + reach * cellSize);
                 ++x)
                for (auto index: cells[y * cellsAcross + x])
                {
                    const auto& triangle = skinTriangles[index];
                    const Vec2 around[] = {
                        flats[triangle[0]], flats[triangle[1]], flats[triangle[2]]};
                    auto distance = 0.f;
                    auto shares = nearestShares(place, around, distance);

                    if (distance > nearest)
                        continue;

                    // Where the skin folds over itself, its outside.
                    auto out = length(rest[triangle[0]] * shares.x + rest[triangle[1]] * shares.y
                                      + rest[triangle[2]] * shares.z);

                    if (distance < nearest || out > outermost)
                    {
                        nearest = distance;
                        outermost = out;
                        best = {triangle, shares};
                    }
                }

        if (nearest <= static_cast<float>(reach) * cellSize)
            break;
    }

    return best;
}

const Vector<Vec3>& CageSurface::shaped(const FaceShape& face) const
{
    if (face == FaceShape {})
        return rest;

    auto lock = std::scoped_lock {shapesLock};

    for (const auto& known: shapes)
        if (known.face == face)
            return *known.points;

    shapes.push_back({face, std::make_unique<const Vector<Vec3>>(makeShaped(face))});
    return *shapes.back().points;
}

Vector<Vec3> CageSurface::makeShaped(const FaceShape& face) const
{
    auto moved = Vector<Vec3> {};
    moved.resize(open.size());
    auto shut = std::max(0.f, 2.f * face.blink - 1.f);
    auto half = face.blink < 0.5f ? 2.f * face.blink : 1.f - shut;

    const std::pair<CageShape, float> shares[] = {
        {CageShape::JawOpen, face.jaw + 0.1f * face.part},
        {CageShape::MouthWide, face.wide},
        {CageShape::MouthRound, face.round},
        {CageShape::LowerLipDrop, face.drop + face.part},
        {CageShape::TeethBared, face.bared},
        {CageShape::Smile, face.smile},
        {CageShape::UpperLipRaise, face.raise + 0.6f * face.part},
        {CageShape::Strain, face.strain},
        {CageShape::BrowUp, face.browUp},
        {CageShape::BrowDown, face.browDown},
        {CageShape::BlinkHalf, half},
        {CageShape::Blink, shut}};

    for (auto [shape, share]: shares)
    {
        const auto& offsets = moves->moves(shape);

        for (int i = 0; share != 0.f && i < offsets.size(); ++i)
            moved[i] += offsets[i] * (1000.f * share);
    }

    // The moves are for the cage's own eyes: smaller ones move less. Only the lids
    // follow the ball: elsewhere moves must add up, or the face's meshes part.
    auto result = rest;

    for (int i = 0; i < moved.size(); ++i)
    {
        auto size = eyeSizeAt(open[i], eye);
        result[i] += Vec3 {moved[i].x * size, moved[i].y * size, moved[i].z};
    }

    for (auto lid: lids)
        result[lid] = rest[lid] + smallerEye(open[lid] + moved[lid], eye, eyeRadius)
                      - smallerEye(open[lid], eye, eyeRadius);

    // The open lids were pushed up and down off the eye: shut, they would not
    // meet. They are pushed anew where they are.
    for (auto lid: lids)
        result[lid] = offTheEye(result[lid] - lidPushes[lid] * face.blink, eye, eyeRadius);

    return result;
}

Vec3 CageSurface::point(const SkinSpot& spot, const FaceShape& face) const
{
    auto place = find(spot);
    const auto& points = shaped(face);
    return (points[place.points[0]] * place.shares.x + points[place.points[1]] * place.shares.y
            + points[place.points[2]] * place.shares.z)
           * 0.001f;
}

Vec3 CageSurface::normal(const SkinSpot& spot) const
{
    auto place = find(spot);
    return normalize(normals[place.points[0]] * place.shares.x
                     + normals[place.points[1]] * place.shares.y
                     + normals[place.points[2]] * place.shares.z);
}

Vec3 CageSurface::lifted(const HeadSurface& egg, const Vec3& point, float clearance) const
{
    // Below it a spot's height is not the one in space.
    constexpr auto lowest = 0.034f;

    if (point.y < lowest)
        return point;

    auto place = point * 1000.f;
    auto spot = SkinSpot {.azimuth = azimuthOf(egg, place), .height = point.y};

    if (place.y > domeStart)
        spot.height = domeHeightOf(egg, place, spot.azimuth) * 0.001f;

    auto out = normal(spot);
    auto above = dot(point - this->point(spot, {}), out);
    return above < clearance ? point + out * (clearance - above) : point;
}

float CageSurface::lipHeight(float x, bool isUpper) const
{
    const auto& curve = lips[isUpper ? 0 : 1];
    const auto& points = curve.points;

    if (x * 1000.f <= points[0].x || x * 1000.f >= points[points.size() - 1].x)
        return 0.f;

    return curve.at(x * 1000.f) * 0.001f;
}

Vector<Vec3> CageSurface::positions(const FaceShape& face) const
{
    const auto& points = shaped(face);
    auto result = Vector<Vec3> {};

    for (auto source: sources)
        result.add(points[source] * 0.001f);

    return result;
}
} // namespace Avenger::Characters
