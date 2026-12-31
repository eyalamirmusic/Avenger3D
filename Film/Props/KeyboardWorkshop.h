#pragma once

#include "Film/Kit/Canvas/CanvasSurface.h"
#include "Film/Props/Keyboards.h"

#include <map>
#include <string>

// What the keyboards of Keyboards.h are put together from; for their own
// sources only.
namespace Avenger::Props
{
// Where a point of `node` is in the space of `root`, one of its parents, with
// everything at rest.
Vec3 pointInRoot(StageBuilder& builder,
                 NodeHandle node,
                 NodeHandle root,
                 const Vec3& point = {});

// A side view, x towards the player and y up, given its width along X.
EACPModels::Primitive
    alongKeys(const Vector<Vec2>& sideView, float width, float edge = 0.f);

// Matt black plastic without the kit's wipe marks, which turn blotchy on a wide
// flat top under grazing light.
EACPModels::Material evenBlack(StageBuilder& builder, float roughness);

// Adds the keys to `keyboard`, their points in its root's space, and sets its
// keyTopHeight and keyboardCentre.
void giveKeys(StageBuilder& builder,
              KeyboardParts& keyboard,
              const KeyBedOptions& options,
              const Vec3& position);

struct KnobStyle
{
    // Across the foot and up, in millimetres.
    float diameter = 13.f;
    float height = 14.f;

    // Printed marks around it, from its lowest setting to its highest.
    int ticks = 0;
    bool isSkirted = false;
};

enum class CapColour
{
    Black,
    Grey,
    Cream,
    Red,
    White
};

// A control panel: a picture with everything a hand can move standing on it.
// Measured in millimetres from the corner at the bass end far from the player,
// y towards the player, which is how the canvas is drawn too.
class ControlPanel
{
public:
    // `centre` places the middle of the panel's surface, facing up when not
    // turned.
    ControlPanel(StageBuilder& builderToUse,
                 KeyboardParts& keyboardToUse,
                 const std::string& nameToUse,
                 const Vec2& millimetres,
                 const TRS& centre,
                 float pixelsPerMillimetre = 5.f);

    // Print. finish() turns it into the panel's surface.
    Canvas canvas;

    void label(const std::string& text,
               const Vec2& position,
               float size = 2.6f,
               const Rgba& colour = hex(0xe9e2cf));

    void knob(const std::string& name,
              const Vec2& position,
              const KnobStyle& style = {},
              const std::string& text = {});
    void button(const std::string& name,
                const Vec2& position,
                const Vec2& size,
                CapColour colour = CapColour::Black,
                const std::string& text = {});
    void slider(const std::string& name,
                const Vec2& position,
                float travel,
                float setting,
                const std::string& text = {});

    // Small lamps and screws, which nobody touches.
    void lamp(const Vec2& position, const Vec3& glow, bool isLit = true);
    void screw(const Vec2& position);

    NodeHandle display(const std::string& name,
                       const Box2& box,
                       const Canvas& picture,
                       float brightness);

    // Lays the picture over a rough or smooth lacquer.
    void finish(EACPModels::Material lacquer);

    // On the panel, `height` millimetres above it.
    Vec3 point(const Vec2& position, float height = 0.f) const;

    void addControl(const std::string& name,
                    ControlKind kind,
                    NodeHandle node,
                    const Vec3& touchOnNode);

    NodeHandle getNode() const { return node; }

private:
    MaterialHandle capMaterial(CapColour colour);
    MeshHandle cachedMesh(const std::string& key,
                          const std::function<MeshHandle()>& make);

    StageBuilder& builder;
    KeyboardParts& keyboard;
    std::string name;
    Vec2 size;
    NodeHandle node;
    std::map<std::string, MeshHandle> meshes;
    std::map<std::string, MaterialHandle> materials;
    int knobCount = 0;
};

// A tablet of 243 x 186 x 7.5 mm lying on its back around the origin, the top
// of the picture at -Z.
NodeHandle addTablet(StageBuilder& builder,
                     const std::string& name,
                     const Canvas& picture,
                     float brightness,
                     const TRS& placement,
                     NodeHandle parent);

// A bar with square section and rubber ends.
void addSquareTube(StageBuilder& builder,
                   const std::string& name,
                   const Vec3& from,
                   const Vec3& to,
                   float width,
                   NodeHandle parent);

// A black lead from a socket on the instrument down to the floor.
void addLead(StageBuilder& builder,
             const std::string& name,
             const Vec3& socket,
             const Vec3& floorEnd,
             NodeHandle parent);
} // namespace Avenger::Props
