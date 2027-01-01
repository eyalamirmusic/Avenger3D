#pragma once

#include "Film/Characters/Head.h"

#include <memory>
#include <mutex>
#include <vector>

// The sculpted head as a surface that can be asked for the skin at a SkinSpot.
// Every point of the subdivided cage gets the spot it stands for: the lids'
// edges are at HeadSurface::eyeLine, the lips meet at mouthLine, the jaw's edge
// is jawLine, wherever they are in space. HeadSurface asks this one when its
// shape is `sculpted`, so whatever is made from spots fits both heads.
namespace Avenger::Characters
{
struct CageSkin;
class CageShapes;

class CageSurface
{
public:
    using Triangle = EACPModels::Array<int, 3>;

    // `egg` is the head without a cage: size, eyes and spots are taken from it.
    explicit CageSurface(const HeadSurface& egg);

    Vec3 point(const SkinSpot& spot, const FaceShape& face) const;
    Vec3 normal(const SkinSpot& spot) const;

    // Moves a point above the jaw to at least `clearance` above the skin.
    Vec3 lifted(const HeadSurface& egg, const Vec3& point, float clearance) const;
    float lipHeight(float x, bool isUpper) const;
    float mouthHalfWidth() const { return halfMouth * 0.001f; }

    // How much lower than HeadSurface::mouthLine the mouth is, in metres.
    static constexpr auto mouthDrop = 0.0024f;

    // The mesh. Where the paint's two edges meet behind, each point is there
    // twice: `twin` is the other one's number, or the point's own.
    struct Corner
    {
        SkinSpot spot;

        // For the skin's grain, in metres.
        Vec2 grain;
        Vec3 colour;
        int twin = 0;

        // See neckShare().
        float neck = 0.f;

        // Behind the lips: 1 just inside them, 2 in the cheeks, 3 at the throat.
        float depth = 0.f;
    };

    // 0 to 1 towards where the skin goes into the neck behind the jaw: it takes
    // on the neck's plain colour and shading there.
    static float neckShare(const Vec3& point);

    // The neck's normal beside a point of the skin.
    static Vec3 neckNormal(const Vec3& point);

    const Vector<Corner>& getCorners() const { return corners; }
    const Vector<Triangle>& getTriangles() const { return triangles; }

    // By triangle, see CageSkin::regions.
    const Vector<int>& getRegions() const { return regions; }

    // In metres, for every corner.
    Vector<Vec3> positions(const FaceShape& face) const;

private:
    // A curve through points by rising x, level beyond its ends.
    struct Curve
    {
        Vector<Vec2> points;

        void add(float x, float y) { points.add({x, y}); }
        void sort();
        float at(float x) const;
    };

    // Between three points of the skin.
    struct Place
    {
        Triangle points;
        Vec3 shares;
    };

    void giveSpots(const HeadSurface& egg, const CageSkin& skin);
    void settle(const CageSkin& skin);
    void addNeck(const CageSkin& skin);
    void addMesh(const CageSkin& skin);
    void addCells();
    Place find(const SkinSpot& spot) const;

    // The skin's points in this shape, in millimetres: `rest` with the moves of
    // CageShapes on its first ones, which are makeCageFace's vertices in their
    // order. Every shape asked for is kept.
    const Vector<Vec3>& shaped(const FaceShape& face) const;
    Vector<Vec3> makeShaped(const FaceShape& face) const;

    struct Shaped
    {
        FaceShape face;
        std::unique_ptr<const Vector<Vec3>> points;
    };

    mutable std::mutex shapesLock;
    mutable std::vector<Shaped> shapes;

    std::shared_ptr<const CageShapes> moves;

    // The eyes, in millimetres, and which points are the skin of lids over them.
    Vec3 eye;
    float eyeRadius = 0.f;
    Vector<int> lids;

    // By point, how far they were moved off the open eye.
    Vector<Vec3> lidPushes;

    // The skin with the cage's larger eyes, which the moves are made for.
    Vector<Vec3> open;

    // Spots as a flat disc, crown in the middle, without a seam or a gap at lips
    // and lids.
    Vec2 flat(const SkinSpot& spot) const;

    float top = 0.f;
    float halfMouth = 0.f;
    Curve lips[2];

    Vector<Vec3> rest, normals;
    Vector<SkinSpot> spots;
    Vector<float> heights;

    // Of the skin's points: those of the cage, then two rings down the neck.
    Vector<Vector<int>> neckFaces;

    Vector<Corner> corners;
    Vector<int> sources;
    Vector<Triangle> triangles;
    Vector<int> regions;

    // The triangles that spots are looked up in, all but those inside holes.
    Vector<Triangle> skinTriangles;
    Vector<Vec2> flats;
    Vector<Vector<int>> cells;
};
} // namespace Avenger::Characters
