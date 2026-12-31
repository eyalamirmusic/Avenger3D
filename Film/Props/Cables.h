#pragma once

#include "Film/Core/StageBuilder.h"

// Instrument cables with their jack plugs. Everything is in the space of the
// parent node, whose floor is `floor` metres up.
namespace Avenger::Props
{
using EACPModels::Vector;

// The rotation that turns a node's +Y along `direction`, for what the lathe
// makes: plugs, jacks, knobs.
Quat pointYAlong(const Vec3& direction);

enum class PlugKind
{
    // No plug: the cable goes straight into what it comes from.
    None,

    // A nickel barrel in line with the socket, 7 cm from the socket's face to
    // the bare cable.
    Straight,

    // Leaves at right angles to the socket, along `leaving`.
    Angled
};

// Where a cable ends. A position alone is enough for an end that lies loose.
struct CableEnd
{
    // The middle of the socket's outer face; the plug's tip goes in behind it.
    Vec3 position;

    // The way out of the socket. Zero points it at the cable's other end, level.
    Vec3 outwards {};

    PlugKind plug = PlugKind::Straight;

    // For an angled plug; zero is down, or level towards the other end where
    // down is no choice.
    Vec3 leaving {};
};

struct CableOptions
{
    std::string name = "Cable";
    float radius = 0.0032f;

    // How much longer than the straight way the part on the floor is: 0.02 is
    // nearly taut, 0.3 wanders about.
    float slack = 0.08f;

    // Which way the slack wanders: another number, another curve.
    int seed = 1;

    float floor = 0.f;

    // Points of the cable's middle to pass through on the way, instead of the
    // wandering. Their heights are kept, but never go below the floor. See
    // cableLoops().
    Vector<Vec3> through;

    // Colours are linear.
    Vec3 colour {0.012f, 0.012f, 0.013f};
    bool blackPlugs = false;

    NodeHandle parent;
};

struct CableParts
{
    NodeHandle root;
    NodeHandle cable;

    // Not valid where there is no plug.
    NodeHandle fromPlug;
    NodeHandle toPlug;

    // The cable's middle line, and its length in metres.
    Vector<Vec3> path;
    float length = 0.f;
};

// Drops from each end to the floor and lies along it in between. Ends less than
// 5 cm apart, seen from above, hang free instead.
CableParts addCable(StageBuilder& builder,
                    const CableEnd& from,
                    const CableEnd& to,
                    const CableOptions& options = {});

struct CoiledCableOptions
{
    std::string name = "CoiledCable";
    float radius = 0.0026f;

    // To the middle of the wire, and how many turns.
    float coilRadius = 0.0105f;
    int turns = 60;

    // How far the middle hangs below the ends, never below the floor.
    float sag = 0.35f;
    float floor = 0.f;
    Vec3 colour {0.012f, 0.012f, 0.013f};
    bool blackPlugs = false;
    NodeHandle parent;
};

// A curly cable, as on an old telephone, hanging between two sockets.
CableParts addCoiledCable(StageBuilder& builder,
                          const CableEnd& from,
                          const CableEnd& to,
                          const CoiledCableOptions& options = {});

// Spare cable lying in uneven loops: points for CableOptions::through. `centre`
// is on the floor; the loops start in the direction `startDegrees`, from +X
// towards +Z.
Vector<Vec3> cableLoops(const Vec3& centre,
                        float radius,
                        float turns,
                        float startDegrees = 0.f,
                        float cableRadius = 0.0032f);
} // namespace Avenger::Props
