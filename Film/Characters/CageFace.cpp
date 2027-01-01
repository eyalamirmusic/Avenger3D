#include "Film/Characters/CageFace.h"

#include "Film/Kit/Materials/FloatImage.h"
#include "Film/Kit/Shapes/MeshOps.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <numbers>
#include <utility>

namespace Avenger::Characters
{
namespace
{
constexpr auto radians = std::numbers::pi_v<float> / 180.f;

// ---------------------------------------------------------------------------
// The left half, in millimetres. The numbers are places on the finished skin:
// fitted() finds the cage that passes through them.

// Columns run from the face's middle to the front of the ear, rows from the
// hairline to under the chin. Column 4 is the line from the eye's inner corner
// down the crease of the nose's wing and past the mouth's corner.
constexpr auto faceColumns = 12;
constexpr auto faceRows = 21;

// clang-format off
constexpr Vec3 facePoints[faceRows][faceColumns] = {
    // 0: the hairline
    {{0,130,85}, {5,130,85}, {11,130,84.5f}, {18,130,83.5f}, {25,130,81.7f}, {33,130,79}, {41,129.5f,75.5f}, {49,129,70}, {57,128,62.5f}, {65,127,51}, {71,126,39}, {75.5f,125,22}},
    // 1: the forehead
    {{0,112,88.5f}, {4.5f,112,88.5f}, {10,112,88.2f}, {16.5f,112,87.3f}, {23.5f,112,85.8f}, {31,112,83.3f}, {39,112,79.8f}, {47,111.5f,75}, {55.5f,111,67.5f}, {64,109,56.5f}, {71.5f,108,41}, {76.5f,107,24}},
    // 2: above the brows
    {{0,97,88.3f}, {4.5f,97,88.5f}, {9.5f,97.5f,88.6f}, {15.5f,98,88.2f}, {22.5f,98.5f,87}, {30,99,85}, {38,99,82}, {46,98,77.5f}, {54.5f,96,70}, {63.5f,94,58}, {71.5f,93,41}, {77,93,24}},
    // 3: the brow ridge
    {{0,85,88.5f}, {4,85,89}, {8.5f,85.5f,90}, {14.5f,86,90.8f}, {21.5f,87,90.5f}, {29.5f,88.5f,88.8f}, {38,89,85.8f}, {46.5f,88,80.8f}, {55,85,72}, {63.5f,83,59}, {71.5f,82,41}, {77.3f,82,23}},
    // 4: under the brow; the eye's upper edge from column 4 to 8
    {{0,76,90}, {3.8f,76,89.2f}, {7.5f,75.5f,86.5f}, {12,75.5f,83}, {18,78,82.5f}, {25.5f,81,83}, {33,81.5f,81.8f}, {41,80.5f,78.2f}, {49.5f,76,71.5f}, {61,73,60}, {71,71,42}, {77.5f,71,22}},
    // 5: the root of the nose; columns 5 to 7 are the eye
    {{0,67,92.5f}, {3.6f,67,91.3f}, {7,66.5f,87.5f}, {10.5f,66,81.5f}, {14.2f,66,77.5f}, {}, {}, {}, {51,67,68}, {61.5f,64,59.5f}, {71,60,42}, {77.8f,60,22}},
    // 6: the eye's lower edge
    {{0,58,96}, {3.8f,58,94.8f}, {7.2f,57.5f,90.5f}, {11,57,84.5f}, {16,55,80.5f}, {23,53.5f,79.8f}, {32,53,80}, {41,54.5f,78}, {50,58,70.5f}, {61.5f,54,60.5f}, {71,50,43}, {78,50,22}},
    // 7: the bridge, the cheek's top
    {{0,47,101}, {4.2f,47,99.8f}, {8,46.5f,95.5f}, {12.2f,46,89.5f}, {17.5f,45.5f,86.2f}, {24.5f,44.5f,85.5f}, {33.5f,44,84.3f}, {43,44.5f,80}, {52.5f,46,72.3f}, {62.5f,44,60}, {71,41,42}, {77.8f,41,21}},
    // 8: above the ball of the nose, the top of its wing
    {{0,38,106.5f}, {5.7f,38,104.7f}, {10.8f,37.3f,99.4f}, {15.4f,35,92.8f}, {19,34.6f,88}, {26.5f,35,88}, {35.5f,34.5f,87}, {45,35,82.2f}, {54.5f,36,73.2f}, {63.5f,34,59.5f}, {70.8f,31,41}, {76.4f,31,20}},
    // 9: the tip, the wing, the crease behind it, the cheek
    {{0,28.8f,112}, {8.4f,28.6f,109.2f}, {13.9f,27.6f,101}, {21.4f,27.6f,93.4f}, {20.7f,27.4f,87.2f}, {28,26,89.6f}, {37,25,88.6f}, {46.5f,25,83}, {55.5f,25,73}, {63.2f,23,58.5f}, {70,20,40}, {75,20,19}},
    // 10: under the tip, the nostril's front rim
    {{0,20.6f,108.8f}, {6.4f,21,106.6f}, {11.8f,22.6f,102}, {20,21.6f,93.2f}, {20.7f,20.6f,87.4f}, {28.8f,18.5f,89.6f}, {38,16.5f,88.4f}, {47,16,82.5f}, {55.6f,15.5f,72.3f}, {62.6f,13,57.5f}, {68.6f,10,39}, {73.4f,9,18}},
    // 11: the columella; column 2 is the nostril
    {{0,17.4f,100.8f}, {3.3f,17.4f,99.3f}, {}, {17.6f,18.5f,91}, {20.4f,16.2f,87.6f}, {29.2f,12,88.8f}, {38.5f,9,87.1f}, {47,7.5f,81.3f}, {55.3f,6,71}, {61.8f,3.5f,56}, {67.3f,1.5f,38}, {71.7f,1,17}},
    // 12: the nose's foot
    {{0,15.8f,94.5f}, {3.8f,15.6f,94}, {8.5f,16,92}, {13.5f,16,90}, {20,13,87.3f}, {29.5f,6,87}, {39,2.5f,85.6f}, {46.8f,0,79.7f}, {54.4f,-1.6f,69.2f}, {60.8f,-2.5f,55}, {66,-2.5f,37.5f}, {70,-2,17}},
    // 13: the groove above the lip
    {{0,11,93.3f}, {3.6f,11.2f,94}, {8,11,93.2f}, {14,10.2f,91}, {22,7.5f,87.5f}, {30.5f,1.5f,86.2f}, {39,-3,83.3f}, {46.6f,-5.6f,78}, {53.5f,-7,67.2f}, {59.6f,-7.5f,54}, {64.6f,-7,36.5f}, {68.2f,-6,16}},
    // 14: just above the lip
    {{0,6.8f,94.6f}, {3.8f,7.6f,95.5f}, {9.5f,6.6f,94.5f}, {17,4.2f,91.3f}, {24.5f,1.2f,87.3f}, {31,-2.5f,85.3f}, {38.3f,-8,82}, {45.6f,-11,76.3f}, {52,-12.5f,66}, {58,-12.5f,52.5f}, {63,-11.5f,35}, {66.4f,-9.5f,15}},
    // 15: beside the mouth, which columns 0 to 3 are
    {{}, {}, {}, {}, {29.5f,-4.5f,84.5f}, {33,-8.5f,83.8f}, {37.5f,-13.5f,80.5f}, {43.8f,-17,74.3f}, {50.2f,-18.5f,64}, {56.2f,-18,51}, {61.3f,-16,33.5f}, {64.4f,-13,14}},
    // 16: just below the lip
    {{0,-18.3f,93}, {5,-18,92.8f}, {11.5f,-16.5f,91.5f}, {18.5f,-13.6f,88.8f}, {25,-10.2f,85.8f}, {30.5f,-14,84}, {35.5f,-19,79.5f}, {41.4f,-23.5f,72.8f}, {47.8f,-24.5f,62.5f}, {54.2f,-23,49.5f}, {59.3f,-20.3f,32.5f}, {62.4f,-16.5f,13}},
    // 17: the hollow above the chin
    {{0,-22,90}, {5,-21.8f,89.9f}, {11,-21,89}, {17.5f,-19.5f,87}, {24,-18,84.3f}, {29,-21,81.5f}, {33.5f,-26,76.5f}, {39,-30,70}, {45,-30.5f,59.5f}, {51.5f,-28,47}, {56.8f,-24.3f,31}, {60.2f,-20,12}},
    // 18: the chin
    {{0,-31.5f,92.5f}, {5,-31.3f,92.2f}, {10.5f,-31,90.5f}, {16.5f,-30.5f,87}, {22,-30.5f,82.5f}, {26.5f,-32,77.5f}, {31,-35,71.5f}, {35.8f,-36.5f,64.5f}, {41.5f,-36,55}, {47.8f,-32.8f,43.5f}, {53.5f,-28.3f,28.5f}, {58.3f,-23.3f,11}},
    // 19: the chin's lower edge, the jaw
    {{0,-41.5f,87}, {4.5f,-41.4f,86.5f}, {9.5f,-41.2f,84.5f}, {14.5f,-41,81}, {19,-41.3f,76}, {23.5f,-42,70.5f}, {28,-43,64.5f}, {32.3f,-42.5f,57.5f}, {37.5f,-40.8f,49}, {43.3f,-37,38.5f}, {49,-32,25}, {54,-26.5f,9}},
    // 20: under the chin
    {{0,-47.5f,74}, {4,-47.5f,73.5f}, {8.5f,-47.4f,72}, {13,-47.3f,69}, {17,-47.3f,65.5f}, {21,-47.5f,61}, {25.5f,-47.7f,55.5f}, {29.5f,-46.6f,49}, {34.5f,-44.5f,41.5f}, {39.5f,-40.5f,32}, {45,-35.5f,20}, {50,-30,7}},
};

// From the middle of the upper lip round the corner (5) to the lower one's.
constexpr auto mouthPoints = 11;

enum MouthRing { LipBorder, LipFull, LipLine, LipInside, Sulcus, Throat, mouthRings };

constexpr Vec3 mouthRing[mouthRings][mouthPoints] = {
    {{0,4.6f,96.2f}, {3.8f,5.8f,96.6f}, {9.5f,4.6f,95.3f}, {16.5f,2,91.7f}, {23,-1.2f,87.5f}, {27.2f,-4.6f,84}, {23,-7.8f,86.3f}, {16.8f,-11.2f,90.3f}, {10.5f,-13.8f,93.3f}, {4.6f,-15.2f,94.7f}, {0,-15.4f,95}},
    {{0,0.8f,98.4f}, {4,1.2f,98.3f}, {10,0.6f,96.6f}, {16.5f,-1,92.8f}, {22.5f,-3,87.6f}, {26.2f,-4.6f,83.3f}, {22.3f,-6,86.8f}, {16.2f,-8,91.8f}, {10.2f,-9.5f,95.6f}, {4.5f,-10.2f,97.6f}, {0,-10.3f,98}},
    {{0,-3.3f,96}, {4.2f,-3.6f,95.8f}, {10,-3.6f,94.4f}, {16,-4,91}, {21.8f,-4.4f,86.3f}, {25,-4.7f,82.2f}, {21.8f,-4.9f,86}, {16,-5,90.6f}, {10,-4.8f,94}, {4.2f,-4.6f,95.4f}, {0,-4.5f,95.6f}},
    {{0,-2.3f,92}, {4.2f,-2.4f,91.8f}, {10,-2.5f,90.5f}, {16,-3,87.3f}, {21.5f,-3.6f,83}, {24.3f,-4.6f,79.5f}, {21.5f,-5.6f,82.8f}, {16,-6.3f,87}, {10,-6.4f,90}, {4.2f,-6.4f,91.3f}, {0,-6.4f,91.5f}},
    {{0,8.5f,91.5f}, {4.2f,8.5f,91.2f}, {10,8,89.5f}, {17,5,85.5f}, {24,1,79}, {28,-4.6f,74}, {24,-10,78}, {17,-14,84.5f}, {10,-16,88}, {4.2f,-16.5f,89.3f}, {0,-16.5f,89.5f}},
    {{0,10,69}, {4,10,69}, {9,9,69}, {14,7,69}, {19,2,68}, {21,-4.6f,67}, {19,-10,68}, {14,-14,69}, {9,-15.5f,69}, {4,-16,69}, {0,-16,69}},
};

// From the front beside the columella, along the wing's rim and back again.
constexpr auto nostrilPoints = 8;
constexpr auto nostrilRings = 3;

constexpr Vec3 nostrilRing[nostrilRings][nostrilPoints] = {
    {{6.2f,19.8f,102.8f}, {10,20.9f,100.9f}, {14.8f,20.2f,97}, {15.9f,18.6f,93}, {13,17.2f,91}, {8.8f,17,92.5f}, {5.5f,17.4f,95}, {4.9f,18.5f,99}},
    {{6.6f,23,101.4f}, {9.8f,24.2f,100}, {13.9f,23.6f,96.8f}, {14.8f,22.3f,93.3f}, {12.5f,21,91.3f}, {9,20.8f,92}, {6.2f,21,94.5f}, {5.6f,22.2f,98.2f}},
    {{5.5f,30,97.5f}, {8,30.5f,97}, {10.5f,30,95}, {11,29,92.5f}, {9.8f,28.5f,90.5f}, {8,28.5f,90.3f}, {6,29,91.5f}, {5.2f,29.5f,94.5f}},
};

// From the inner corner's top over the upper lid to the outer corner (5) and
// back along the lower lid to the inner corner (11). x and y from the eye's
// centre; z is how far the point is off the ball that the lids lie on.
constexpr auto eyePoints = 12;

enum EyeRing { LidFold, LidMiddle, LidEdge, LidMargin, LidBack, eyeRings };

constexpr Vec3 eyeRing[eyeRings][eyePoints] = {
    {{-12,6.5f,1}, {-6.5f,10,1.6f}, {0,11.2f,1.8f}, {6.5f,10.5f,1.8f}, {12.5f,7.6f,1.4f}, {17.5f,0.6f,0}, {12.3f,-6.5f,0}, {6,-9,0}, {0,-9.6f,0}, {-6.3f,-8.6f,0}, {-12.5f,-5.5f,0}, {-17,-1.5f,0.8f}},
    {{-11.3f,3.8f,0.3f}, {-6,6.9f,0.3f}, {0,7.9f,0.3f}, {6,7.2f,0.3f}, {11.5f,4.8f,0.3f}, {15.8f,0.4f,0.2f}, {11.2f,-4.3f,0.6f}, {5.5f,-6.2f,0.6f}, {0,-6.7f,0.6f}, {-6,-6,0.6f}, {-11.6f,-3.8f,0.4f}, {-15.7f,-1.4f,0.2f}},
    {{-10.5f,2,0.6f}, {-5.5f,4.3f,0.6f}, {0,5,0.6f}, {5.5f,4.4f,0.6f}, {10.3f,2.6f,0.6f}, {14,0.2f,0.3f}, {10,-2.4f,0.5f}, {5,-3.9f,0.5f}, {0,-4.3f,0.5f}, {-5.5f,-3.8f,0.5f}, {-10.8f,-2.3f,0.4f}, {-14.5f,-1.2f,0}},
    {{-10.3f,1.8f,-0.4f}, {-5.4f,4.1f,-0.4f}, {0,4.8f,-0.4f}, {5.4f,4.2f,-0.4f}, {10.1f,2.4f,-0.4f}, {13.5f,0.2f,-0.7f}, {9.8f,-2.1f,-0.4f}, {4.9f,-3.5f,-0.4f}, {0,-3.9f,-0.4f}, {-5.4f,-3.4f,-0.4f}, {-10.5f,-2,-0.5f}, {-13.9f,-1.1f,-1}},
    {{-10.8f,5,-0.4f}, {-5.8f,8.2f,-0.4f}, {0,9,-0.4f}, {5.8f,8.4f,-0.4f}, {10.8f,5.4f,-0.4f}, {14.6f,0.2f,-3}, {10.6f,-5,-0.4f}, {5.4f,-7,-0.4f}, {0,-7.4f,-0.4f}, {-5.8f,-6.8f,-0.4f}, {-11,-4.8f,-0.4f}, {-14.8f,-1.1f,-3}},
};
// clang-format on

// The ball that the lids lie on, wider than the eye: the cornea stands out.
constexpr auto lidClearance = 1.1f;

// ---------------------------------------------------------------------------
// The skull and the neck's plug, which hair and collar cover: a plain egg.

constexpr auto skullColumns = 5;
constexpr auto allColumns = faceColumns + skullColumns;
constexpr auto neckRows = 2;
constexpr auto allRows = faceRows + neckRows;
constexpr auto crownRings = 3;

Vec3 skullPoint(int row, int column)
{
    const auto& ear = facePoints[row][faceColumns - 1];
    auto share = static_cast<float>(column - faceColumns + 1) / skullColumns;
    auto turn = 90.f * radians * share;
    auto back = 58.f + 46.f * smoothStep(-35.f, 60.f, ear.y) - 12.f * smoothStep(80.f, 140.f, ear.y);
    auto nape = ear.y - 10.f * share * smoothStep(25.f, -25.f, ear.y);
    return {ear.x * std::cos(turn), nape, ear.z - (back + ear.z) * std::sin(turn)};
}

Vec3 gridPoint(int row, int column)
{
    if (row >= faceRows)
    {
        // Inwards to the plug, below the skin of the neck.
        auto rim = gridPoint(faceRows - 1, column);
        auto flat = std::hypot(rim.x, rim.z);
        auto plug = Vec3 {rim.x / flat * 40.f, std::min(rim.y - 2.f, -34.f), rim.z / flat * 40.f};

        if (row == faceRows)
            return lerp(rim, plug, 0.55f) + Vec3 {0.f, -1.5f, 0.f};

        return plug + Vec3 {0.f, -8.f, 0.f};
    }

    return column < faceColumns ? facePoints[row][column] : skullPoint(row, column);
}

Vec3 crownPoint(int ring, int column)
{
    static constexpr float heights[] = {160.f, 180.f, 188.f};
    static constexpr float scales[] = {0.88f, 0.60f, 0.27f};
    auto rim = gridPoint(0, column);
    auto middle = -6.f;
    return {rim.x * scales[ring], heights[ring], middle + (rim.z - middle) * scales[ring]};
}

// ---------------------------------------------------------------------------

struct Edge
{
    int from = 0;
    int to = 0;

    auto operator<=>(const Edge&) const = default;
};

Edge edgeOf(int a, int b)
{
    return {std::min(a, b), std::max(a, b)};
}

struct Cage
{
    // What a point is, carried along when the cage is subdivided: lips, inside of
    // the mouth, inside of a nostril.
    Vector<Vec3> points, tags;
    Vector<CageLabel> labels;
    Vector<Vector<int>> faces;
    Vector<int> regions;

    // By face: 1 at the back and top of the skull, which need no detail.
    Vector<int> plain;
    std::map<Edge, float> creases;
};

CageLabel mixed(const CageLabel& a, const CageLabel& b, float share)
{
    auto mix = [share](float from, float to) { return from + (to - from) * share; };
    return {mix(a.ring, b.ring), mix(a.under, b.under), mix(a.hole, b.hole), mix(a.upper, b.upper)};
}

struct EdgeUse
{
    int faces[2] = {-1, -1};
    int count = 0;
    int point = 0;
    float crease = 0.f;
};

// One step of Catmull-Clark. The old points keep their numbers. Borders are
// curves of their own, and so are creases, as far as they are sharp.
Cage subdivided(const Cage& cage)
{
    auto result = Cage {};
    auto edges = std::map<Edge, EdgeUse> {};
    const auto pointCount = cage.points.size();

    auto forEdges = [](const Vector<int>& face, auto&& act)
    {
        for (int i = 0; i < face.size(); ++i)
            act(face[i], face[(i + 1) % face.size()]);
    };

    for (int f = 0; f < cage.faces.size(); ++f)
        forEdges(cage.faces[f],
                 [&](int a, int b)
                 {
                     auto& use = edges[edgeOf(a, b)];
                     use.faces[std::min(use.count++, 1)] = f;
                 });

    auto nextPoint = pointCount + cage.faces.size();

    for (auto& [edge, use]: edges)
    {
        use.point = nextPoint++;

        if (auto found = cage.creases.find(edge); found != cage.creases.end())
            use.crease = found->second;

        if (use.count < 2)
            use.crease = 100.f;
    }

    auto smoothed = [&](const Vector<Vec3>& old)
    {
        auto now = Vector<Vec3> {};
        now.resize(nextPoint);

        for (int f = 0; f < cage.faces.size(); ++f)
        {
            auto sum = Vec3 {};

            for (auto corner: cage.faces[f])
                sum += old[corner];

            now[pointCount + f] = sum / static_cast<float>(cage.faces[f].size());
        }

        struct Around
        {
            Vec3 faces, middles, creased;
            int count = 0;
            int creases = 0;
            float sharp = 0.f;
        };

        auto around = Vector<Around> {};
        around.resize(pointCount);

        for (int f = 0; f < cage.faces.size(); ++f)
            for (auto corner: cage.faces[f])
                around[corner].faces += now[pointCount + f];

        for (const auto& [edge, use]: edges)
        {
            auto middle = (old[edge.from] + old[edge.to]) * 0.5f;
            auto soft = use.count < 2 ? middle
                                      : (middle * 2.f + now[pointCount + use.faces[0]]
                                         + now[pointCount + use.faces[1]])
                                            * 0.25f;
            now[use.point] = lerp(soft, middle, std::min(use.crease, 1.f));

            for (auto [end, other]: {std::pair {edge.from, edge.to}, std::pair {edge.to, edge.from}})
            {
                auto& here = around[end];
                here.middles += middle;
                ++here.count;

                if (use.crease > 0.f)
                {
                    here.creased += old[other];
                    here.sharp += use.crease;
                    ++here.creases;
                }
            }
        }

        for (int p = 0; p < pointCount; ++p)
        {
            const auto& here = around[p];
            auto n = static_cast<float>(here.count);

            // On a border there is one face fewer, but then the crease decides.
            auto soft = (here.faces / n + here.middles * (2.f / n) + old[p] * (n - 3.f)) / n;

            if (here.creases == 2)
            {
                auto curve = old[p] * 0.75f + here.creased * 0.125f;
                soft = lerp(soft, curve, std::min(here.sharp * 0.5f, 1.f));
            }

            now[p] = soft;
        }

        return now;
    };

    result.points = smoothed(cage.points);
    result.tags = smoothed(cage.tags);
    result.labels = cage.labels;
    result.labels.resize(nextPoint);

    for (const auto& [edge, use]: edges)
        result.labels[use.point] = mixed(cage.labels[edge.from], cage.labels[edge.to], 0.5f);

    for (int f = 0; f < cage.faces.size(); ++f)
    {
        const auto& face = cage.faces[f];
        auto& middle = result.labels[pointCount + f];
        middle = cage.labels[face[0]];

        for (int i = 1; i < face.size(); ++i)
            middle = mixed(middle, cage.labels[face[i]], 1.f / static_cast<float>(i + 1));

        for (int i = 0; i < face.size(); ++i)
        {
            auto before = face[(i + face.size() - 1) % face.size()];
            auto after = face[(i + 1) % face.size()];
            auto quad = Vector<int> {};
            quad.add(face[i]);
            quad.add(edges[edgeOf(face[i], after)].point);
            quad.add(pointCount + f);
            quad.add(edges[edgeOf(before, face[i])].point);
            result.faces.add(quad);
            result.regions.add(cage.regions[f]);
            result.plain.add(cage.plain[f]);
        }
    }

    for (const auto& [edge, use]: edges)
        if (use.count == 2 && use.crease > 1.f)
        {
            result.creases[edgeOf(edge.from, use.point)] = use.crease - 1.f;
            result.creases[edgeOf(use.point, edge.to)] = use.crease - 1.f;
        }

    return result;
}

Cage subdivided(Cage cage, int levels)
{
    for (int i = 0; i < levels; ++i)
        cage = subdivided(cage);

    return cage;
}

// The cage whose skin passes through this one's points.
Cage fitted(const Cage& wanted)
{
    auto cage = wanted;

    for (int round = 0; round < 6; ++round)
    {
        auto skin = subdivided(cage, 2);

        // The crown's narrow bands would fold over, and hair covers it.
        for (int i = 0; i < cage.points.size(); ++i)
            if (wanted.points[i].y < 150.f)
                cage.points[i] += (wanted.points[i] - skin.points[i]) * 0.8f;
    }

    return cage;
}

// ---------------------------------------------------------------------------
// Singing

Vec3 jawTurned(const Vec3& point, float share)
{
    auto hinge = HeadSurface::jawHinge() * 1000.f;
    auto turn = cageJawDegrees * radians * share;
    auto y = point.y - hinge.y;
    auto z = point.z - hinge.z;
    return {point.x,
            hinge.y + y * std::cos(turn) - z * std::sin(turn),
            hinge.z + y * std::sin(turn) + z * std::cos(turn)};
}

// clang-format off
// How much of the jaw's turn each point of the grid follows, from row 11 on.
constexpr float jawShares[][faceColumns] = {
    {0, 0, 0, 0, 0, 0, 0.04f, 0.08f, 0.12f, 0.2f, 0.3f, 0.4f},
    {0, 0, 0, 0, 0, 0.05f, 0.13f, 0.2f, 0.28f, 0.36f, 0.45f, 0.5f},
    {0, 0, 0, 0, 0.03f, 0.13f, 0.25f, 0.34f, 0.42f, 0.5f, 0.6f, 0.6f},
    {0, 0, 0, 0.03f, 0.14f, 0.28f, 0.42f, 0.5f, 0.58f, 0.65f, 0.7f, 0.7f},
    {0, 0, 0, 0, 0.44f, 0.52f, 0.62f, 0.7f, 0.75f, 0.8f, 0.8f, 0.8f},
    {1, 1, 1, 0.95f, 0.82f, 0.8f, 0.83f, 0.87f, 0.9f, 0.9f, 0.9f, 0.85f},
    {1, 1, 1, 1, 0.97f, 0.94f, 0.95f, 0.96f, 0.97f, 0.97f, 0.95f, 0.9f},
    {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0.9f},
    {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0.95f, 0.85f},
    {0.85f, 0.85f, 0.85f, 0.85f, 0.85f, 0.85f, 0.85f, 0.8f, 0.8f, 0.7f, 0.6f, 0.5f},
};

constexpr float mouthShares[mouthPoints] = {0, 0, 0, 0.03f, 0.15f, 0.44f, 0.8f, 0.95f, 1, 1, 1};

// The upper lip goes up and lies back on the teeth, the corners come in, the
// lower lip stretches.
constexpr Vec3 mouthMoves[mouthRings][mouthPoints] = {
    {{0,1.6f,-0.5f}, {0,1.6f,-0.5f}, {0,1.5f,-0.5f}, {-0.3f,1,-0.6f}, {-0.8f,0.4f,-0.6f}, {-1.2f,0,-0.8f}, {-0.8f,0,-0.4f}, {0,0,0}, {0,0,0}, {0,0,0}, {0,0,0}},
    {{0,2,-1}, {0,2,-1}, {0,1.8f,-1}, {-0.3f,1.4f,-0.9f}, {-1,0.8f,-0.6f}, {-1.6f,0,-0.8f}, {-1,-0.4f,-0.4f}, {0,-0.6f,-0.4f}, {0,-0.6f,-0.6f}, {0,-0.6f,-0.8f}, {0,-0.6f,-0.8f}},
    {{0,2.8f,-1.6f}, {0,2.8f,-1.6f}, {0,2.6f,-1.5f}, {-0.3f,2.2f,-1.2f}, {-1,1.4f,-0.7f}, {-2,0,-0.8f}, {-1,-0.8f,-0.5f}, {0,-1,-0.8f}, {0,-1,-1}, {0,-1,-1}, {0,-1,-1}},
    {{0,3.2f,-0.8f}, {0,3.2f,-0.8f}, {0,3,-0.8f}, {-0.3f,2.6f,-0.8f}, {-1,1.8f,-0.6f}, {-2,0,-0.6f}, {-1,-1,-0.4f}, {0,-1.2f,-0.4f}, {0,-1.2f,-0.4f}, {0,-1.2f,-0.4f}, {0,-1.2f,-0.4f}},
    {{}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}},
    {{}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}},
};
// clang-format on

Vec3 sungGridPoint(int row, int column)
{
    auto point = gridPoint(row, column);
    auto share = 0.f;

    if (row >= 11 && row < faceRows)
    {
        share = jawShares[row - 11][std::min(column, faceColumns - 1)];

        // Behind the ear the head stays as it is.
        if (column >= faceColumns)
            share *= std::max(0.f, 1.f - 0.5f * static_cast<float>(column - faceColumns + 1));
    }
    else if (row == faceRows && column < faceColumns)
        share = 0.3f;

    point = jawTurned(point, share);

    if (row >= 13 && row <= 14 && column < 5)
        point += Vec3 {0.f, row == 13 ? 0.7f : 1.4f, -0.3f} * (column == 4 ? 0.4f : 1.f);

    return point;
}

// ---------------------------------------------------------------------------

float softMax(float a, float b, float softness)
{
    auto h = std::clamp(0.5f + 0.5f * (a - b) / softness, 0.f, 1.f);
    return b + (a - b) * h + softness * h * (1.f - h);
}

Vec3 lidPoint(const Vec3& centre, float radius, const Vec3& place)
{
    auto ball = radius + lidClearance + place.z;
    auto depth = std::sqrt(std::max(ball * ball - place.x * place.x - place.y * place.y, 0.f));

    // The corners do not follow the ball back into the head.
    auto socket = radius + lidClearance + place.z - (place.x < 0.f ? 4.2f : 7.4f);
    return centre + Vec3 {place.x, place.y, softMax(depth, socket, 1.6f)};
}

// Numbers the half's points and joins them.
class CageBuilder
{
public:
    CageBuilder(const Vec3& eyeCentreToUse, float eyeRadiusToUse, bool isSungToUse)
        : eyeCentre(eyeCentreToUse)
        , eyeRadius(eyeRadiusToUse)
        , isSung(isSungToUse)
    {
        addGrid();
        addCrown();
        addEye();
        addNostril();
        addMouth();
    }

    int handPlaced() const { return placed; }

    Cage mirrored() const
    {
        auto whole = half;
        auto partner = Vector<int> {};

        for (int i = 0; i < half.points.size(); ++i)
        {
            auto point = half.points[i];

            if (isMiddle[i])
            {
                whole.points[i].x = 0.f;
                partner.add(i);
                continue;
            }

            partner.add(whole.points.size());
            whole.points.add({-point.x, point.y, point.z});
            whole.tags.add(half.tags[i]);
            whole.labels.add(half.labels[i]);
        }

        for (int f = 0; f < half.faces.size(); ++f)
        {
            const auto& face = half.faces[f];
            whole.regions.add(half.regions[f] == 0 ? 0 : 2);
            whole.plain.add(half.plain[f]);
            auto other = Vector<int> {};

            for (int i = face.size() - 1; i >= 0; --i)
                other.add(partner[face[i]]);

            whole.faces.add(other);
        }

        for (const auto& [edge, sharpness]: half.creases)
            whole.creases[edgeOf(partner[edge.from], partner[edge.to])] = sharpness;

        return whole;
    }

private:
    int add(const Vec3& point,
            const Vec3& tag = {},
            bool middle = false,
            const CageLabel& label = {})
    {
        half.points.add(point);
        half.tags.add(tag);
        half.labels.add(label);
        isMiddle.add(middle);
        return half.points.size() - 1;
    }

    void join(int a, int b, int c, int d)
    {
        auto face = Vector<int> {};

        for (auto corner: {a, b, c, d})
            face.add(corner);

        addFace(face);
    }

    void addFace(const Vector<int>& face)
    {
        half.faces.add(face);
        half.regions.add(region);
        half.plain.add(isPlain ? 1 : 0);
    }

    static CageLabel gridLabel(int row)
    {
        static constexpr float unders[] = {0.f, 0.4f, 0.75f, 1.f};
        return {.under = row < faceRows - 2 ? -1.f : unders[row - faceRows + 2]};
    }

    // For the rings round eyes and mouth, whose points run along the upper side
    // to `corner` and back along the lower one; an eye's end in its other corner.
    static float upperOf(int index, int corner, int count)
    {
        if (index == corner || (count == eyePoints && index == count - 1))
            return 0.f;

        return index < corner ? 1.f : -1.f;
    }

    static bool isInHole(int row, int column)
    {
        return (row == 5 && column > 4 && column < 8) || (row == 11 && column == 2)
               || (row == 15 && column < 4);
    }

    // The cell between this row and column and the next ones.
    static bool isHoleCell(int row, int column)
    {
        return ((row == 4 || row == 5) && column >= 4 && column < 8)
               || ((row == 10 || row == 11) && (column == 1 || column == 2))
               || ((row == 14 || row == 15) && column < 4);
    }

    void addGrid()
    {
        for (int row = 0; row < allRows; ++row)
            for (int column = 0; column < allColumns; ++column)
            {
                if (isInHole(row, column))
                {
                    grid[row][column] = -1;
                    continue;
                }

                auto isEnd = column == 0 || column == allColumns - 1;
                grid[row][column] = add(isSung ? sungGridPoint(row, column) : gridPoint(row, column),
                                        {},
                                        isEnd,
                                        gridLabel(row));
                placed += row < faceRows && column < faceColumns ? 1 : 0;
            }

        for (int row = 0; row + 1 < allRows; ++row)
            for (int column = 0; column + 1 < allColumns; ++column)
                if (region = row < lowerRow ? 1 : 0, isPlain = column > faceColumns;
                    !isHoleCell(row, column))
                    join(grid[row][column],
                         grid[row + 1][column],
                         grid[row + 1][column + 1],
                         grid[row][column + 1]);

        // Behind the nose's wing.
        for (int row = 8; row < 11; ++row)
            half.creases[edgeOf(grid[row][4], grid[row + 1][4])] = 0.5f;
    }

    void addCrown()
    {
        region = 1;
        isPlain = true;
        auto below = Vector<int> {};

        for (int column = 0; column < allColumns; ++column)
            below.add(grid[0][column]);

        for (int ring = 0; ring < crownRings; ++ring)
        {
            auto above = Vector<int> {};

            for (int column = 0; column < allColumns; ++column)
                above.add(
                    add(crownPoint(ring, column), {}, column == 0 || column == allColumns - 1));

            for (int column = 0; column + 1 < allColumns; ++column)
                join(above[column], below[column], below[column + 1], above[column + 1]);

            below = above;
        }

        closeHalf(below, true);
    }

    // Closes a half ring whose ends are in the middle with bands across it.
    void closeHalf(const Vector<int>& ring, bool isTurned = false)
    {
        auto last = ring.size() - 1;

        for (int i = 0; i < last - i; ++i)
        {
            auto face = Vector<int> {};
            face.add(ring[last - i]);

            if (last - i - 1 > i + 1)
                face.add(ring[last - i - 1]);

            face.add(ring[i + 1]);
            face.add(ring[i]);

            if (isTurned)
                std::reverse(face.begin(), face.end());

            addFace(face);
        }
    }

    // `outer` runs clockwise, seen from outside.
    void joinRings(const Vector<int>& outer, const Vector<int>& inner, bool isClosed)
    {
        auto count = outer.size();

        for (int i = 0; i < (isClosed ? count : count - 1); ++i)
        {
            auto next = (i + 1) % count;
            join(outer[i], inner[i], inner[next], outer[next]);
        }
    }

    void crease(const Vector<int>& ring, float sharpness, bool isClosed)
    {
        for (int i = 0; i < (isClosed ? ring.size() : ring.size() - 1); ++i)
            half.creases[edgeOf(ring[i], ring[(i + 1) % ring.size()])] = sharpness;
    }

    void addEye()
    {
        auto outer = Vector<int> {};

        for (int column = 4; column <= 8; ++column)
            outer.add(grid[4][column]);

        outer.add(grid[5][8]);

        for (int column = 8; column >= 4; --column)
            outer.add(grid[6][column]);

        outer.add(grid[5][4]);
        region = 1;
        isPlain = false;

        for (int ring = 0; ring < eyeRings; ++ring)
        {
            static constexpr float ringLabels[] = {1.f, 0.5f, 0.f, -1.f, -2.f};
            auto inner = Vector<int> {};

            for (int i = 0; i < eyePoints; ++i)
                inner.add(add(lidPoint(eyeCentre, eyeRadius, eyeRing[ring][i]),
                              {0.f, ring == LidMargin ? 0.35f : ring == LidBack ? 0.6f : 0.f, 0.f},
                              false,
                              {.ring = ringLabels[ring],
                               .hole = CageLabel::Eye,
                               .upper = upperOf(i, 5, eyePoints)}));

            joinRings(outer, inner, true);

            if (ring == LidEdge || ring == LidMargin)
                crease(inner, 1.f, true);

            placed += inner.size();
            outer = inner;
        }
    }

    void addNostril()
    {
        auto outer = Vector<int> {};

        for (auto [row, column]: {std::pair {10, 1},
                                  std::pair {10, 2},
                                  std::pair {10, 3},
                                  std::pair {11, 3},
                                  std::pair {12, 3},
                                  std::pair {12, 2},
                                  std::pair {12, 1},
                                  std::pair {11, 1}})
            outer.add(grid[row][column]);

        region = 0;

        for (int ring = 0; ring < nostrilRings; ++ring)
        {
            auto inner = Vector<int> {};

            for (const auto& place: nostrilRing[ring])
                inner.add(add(place,
                              {0.f, 0.f, ring == 0 ? 0.1f : ring == 1 ? 0.85f : 1.f},
                              false,
                              {.ring = static_cast<float>(-ring), .hole = CageLabel::Nostril}));

            joinRings(outer, inner, true);
            placed += inner.size();
            outer = inner;
        }

        join(outer[7], outer[6], outer[1], outer[0]);
        join(outer[6], outer[5], outer[2], outer[1]);
        join(outer[5], outer[4], outer[3], outer[2]);
    }

    void addMouth()
    {
        static constexpr float lipTags[] = {0.45f, 1.f, 1.f, 0.7f, 0.f, 0.f};
        static constexpr float insideTags[] = {0.f, 0.f, 0.f, 0.4f, 1.f, 1.f};
        static constexpr float ringLabels[] = {0.5f, 0.25f, 0.f, -1.f, -2.f, -3.f};
        auto outer = Vector<int> {};
        region = 0;

        for (int column = 0; column <= 4; ++column)
            outer.add(grid[14][column]);

        outer.add(grid[15][4]);

        for (int column = 4; column >= 0; --column)
            outer.add(grid[16][column]);

        for (int ring = 0; ring < mouthRings; ++ring)
        {
            auto inner = Vector<int> {};

            for (int i = 0; i < mouthPoints; ++i)
            {
                auto place = mouthRing[ring][i];

                if (isSung)
                    place = jawTurned(place, mouthShares[i]) + mouthMoves[ring][i];

                inner.add(add(place,
                              {lipTags[ring], insideTags[ring], ring == Throat ? 1.f : 0.f},
                              i == 0 || i == mouthPoints - 1,
                              {.ring = ringLabels[ring],
                               .hole = CageLabel::Mouth,
                               .upper = upperOf(i, 5, mouthPoints)}));
            }

            joinRings(outer, inner, false);

            if (ring == LipBorder)
                crease(inner, 0.6f, false);

            placed += inner.size();
            outer = inner;
        }

        closeHalf(outer);
    }

    Vec3 eyeCentre;
    float eyeRadius = 0.f;
    bool isSung = false;
    Cage half;
    Vector<int> isMiddle;
    int grid[allRows][allColumns] {};
    int placed = 0;

    // Of the faces being added, see CageSkin. The seam is the grid's row at the
    // top of the cheeks, 47 mm up as HeadSurface::faceSplit is.
    int region = 0;
    bool isPlain = false;
    static constexpr auto lowerRow = 7;
};

CageBuilder cageBuilder(const HeadSurface& surface, bool isSung)
{
    return {surface.eyeCentre(0) * 1000.f, surface.eyeRadius() * 1000.f, isSung};
}

// Nobody's two halves are the same. Nothing near the eyes moves.
Vec3 uneven(const Vec3& point, float amount)
{
    auto low = smoothStep(50.f, 25.f, point.y) * smoothStep(20.f, 60.f, point.z);
    auto right = smoothStep(4.f, -30.f, point.x);
    return point
           + Vec3 {0.7f * bell(point.y - 26.f, 14.f), -1.3f * right + 0.3f, 0.f} * (low * amount);
}

Vec3 paint(const Vec3& point, const Vec3& tag)
{
    auto ax = std::abs(point.x);
    auto colour = Vec3 {1.f, 1.f, 1.f};

    // Shaved, but dark: over the lip, on the chin and along the jaw.
    auto jaw = smoothStep(6.f, -12.f, point.y - 0.35f * std::max(ax - 30.f, 0.f));
    auto moustache = bell(point.y - 9.f, 7.f) * smoothStep(34.f, 18.f, ax);
    auto beard = std::max(jaw, moustache) * smoothStep(-6.f, 20.f, point.z);
    colour = colour * lerp(Vec3 {1.f, 1.f, 1.f}, Vec3 {0.80f, 0.83f, 0.88f}, beard);

    // Blood shows in the nose, the cheeks and round the eyes.
    auto red = 0.6f * bell(ax - 40.f, 16.f) * bell(point.y - 32.f, 18.f)
               + 0.8f * bell(point.x, 20.f) * bell(point.y - 27.f, 10.f);
    colour = colour * lerp(Vec3 {1.f, 1.f, 1.f}, Vec3 {1.02f, 0.88f, 0.86f}, red);

    auto lip = std::clamp(tag.x, 0.f, 1.f);
    auto inside = std::clamp(tag.y, 0.f, 1.f);
    auto dark = std::clamp(tag.z, 0.f, 1.f);
    colour = lerp(colour, Vec3 {0.90f, 0.66f, 0.68f}, smoothStep(0.15f, 0.9f, lip));
    colour = lerp(colour, Vec3 {0.62f, 0.26f, 0.24f}, smoothStep(0.f, 0.9f, inside));
    return lerp(colour, Vec3 {0.10f, 0.04f, 0.035f}, dark);
}
} // namespace

CageSkin makeCageSkin(const HeadSurface& surface)
{
    auto skin = subdivided(fitted(cageBuilder(surface, false).mirrored()), 2);

    for (auto& point: skin.points)
        point = uneven(point, 1.f);

    auto result = CageSkin {.points = skin.points, .tags = skin.tags, .labels = skin.labels};

    // The last step's four faces for each of its faces have a corner of it, the
    // next edge's middle, its own middle and the edge's before. Plain ones are
    // put together again, but for the middles that a detailed neighbour needs.
    auto isDetailed = Vector<int> {};
    isDetailed.resize(skin.points.size(), 0);

    for (int f = 0; f < skin.faces.size(); ++f)
        if (skin.plain[f] == 0)
            for (auto corner: skin.faces[f])
                isDetailed[corner] = 1;

    for (int f = 0; f < skin.faces.size(); f += 4)
    {
        auto add = [&](const Vector<int>& face)
        {
            result.faces.add(face);
            result.regions.add(skin.regions[f]);
        };

        if (skin.plain[f] == 0)
        {
            for (auto i: {0, 1, 2, 3})
                add(skin.faces[f + i]);

            continue;
        }

        auto outline = Vector<int> {};

        for (auto i: {0, 1, 2, 3})
        {
            outline.add(skin.faces[f + i][0]);

            if (auto middle = skin.faces[f + i][1]; isDetailed[middle] != 0)
                outline.add(middle);
        }

        if (outline.size() == 4)
        {
            add(outline);
            continue;
        }

        for (int i = 0; i < outline.size(); ++i)
        {
            auto part = Vector<int> {};
            part.add(skin.faces[f][2]);
            part.add(outline[i]);
            part.add(outline[(i + 1) % outline.size()]);
            add(part);
        }
    }

    // The open end: edges that only one face has, joined up.
    auto next = std::map<int, int> {};

    for (const auto& face: result.faces)
        for (int i = 0; i < face.size(); ++i)
        {
            auto from = face[i];
            auto to = face[(i + 1) % face.size()];

            if (skin.labels[from].under > 0.99f && skin.labels[to].under > 0.99f)
                next[from] = to;
        }

    const auto count = static_cast<int>(next.size());

    for (int i = 0, at = count > 0 ? next.begin()->first : 0; i < count; ++i, at = next[at])
        result.neckLoop.add(at);

    return result;
}

CageFaceCount cageFaceCount()
{
    auto builder = cageBuilder(HeadSurface {{}}, false);
    auto whole = builder.mirrored();
    return {builder.handPlaced(), whole.points.size(), whole.faces.size()};
}

Primitive makeCageFace(const HeadSurface& surface, const CageFaceSettings& settings)
{
    auto skinOf = [&](bool isSung)
    { return subdivided(fitted(cageBuilder(surface, isSung).mirrored()), settings.levels); };

    auto skin = skinOf(false);

    if (settings.open != 0.f)
    {
        auto sung = skinOf(true);

        for (int i = 0; i < skin.points.size(); ++i)
            skin.points[i] = lerp(skin.points[i], sung.points[i], settings.open);
    }

    auto mesh = Primitive {};

    for (int i = 0; i < skin.points.size(); ++i)
    {
        auto point = uneven(skin.points[i], settings.asymmetry);
        auto vertex = EACPModels::Vertex {};
        vertex.position = point * 0.001f;

        // Metres round the head: the seam is behind.
        vertex.uv0 = {0.085f * std::atan2(point.x, point.z), vertex.position.y};

        if (settings.isPainted)
        {
            auto colour = paint(point, skin.tags[i]);
            vertex.colour = {colour.x, colour.y, colour.z, 1.f};
        }

        mesh.vertices.add(vertex);
    }

    for (const auto& face: skin.faces)
        for (auto corner: {0, 1, 2, 0, 2, 3})
            mesh.indices.add(static_cast<std::uint32_t>(face[corner]));

    // In millimetres: normalize() gives nothing for the cross products of metres.
    auto normals = Vector<Vec3> {};
    normals.resize(skin.points.size());

    for (int i = 0; i < mesh.indices.size(); i += 3)
    {
        auto corner = [&](int number) { return static_cast<int>(mesh.indices[i + number]); };
        auto place = [&](int number) { return mesh.vertices[corner(number)].position * 1000.f; };
        auto across = cross(place(1) - place(0), place(2) - place(0));

        for (auto number: {0, 1, 2})
            normals[corner(number)] += across;
    }

    for (int i = 0; i < normals.size(); ++i)
        mesh.vertices[i].normal = normalize(normals[i]);

    mesh = Shapes::withTangents(std::move(mesh));
    mesh.bounds = Shapes::boundsOf(mesh);
    return mesh;
}
} // namespace Avenger::Characters
