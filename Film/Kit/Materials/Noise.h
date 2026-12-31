#pragma once

#include <EACPModels/Common.h>

#include <cstdint>

// Noise that tiles: every function takes a texture coordinate, 0 to 1 across
// the texture, and repeats exactly outside it. The same arguments always give
// the same value.
namespace Avenger::Noise
{
using EACPModels::Vec2;

// How many noise cells fit across a texture. Fewer cells along one axis
// stretch the noise along it.
struct Cells
{
    int x = 8;
    int y = 8;
};

// The cells that make features of about `feature` metres on a texture that
// covers `size` metres, at least one each way.
Cells cellsOf(const Vec2& size, const Vec2& feature);
Cells cellsOf(const Vec2& size, float feature);

// A random number for a pair of integers, 0 to 1.
float randomAt(int x, int y, std::uint32_t seed);

// Smooth random blobs, 0 to 1.
float value(const Vec2& uv, const Cells& cells, std::uint32_t seed = 0);

// Perlin's noise, -1 to 1 and 0 on average.
float gradient(const Vec2& uv, const Cells& cells, std::uint32_t seed = 0);

// Gradient noise summed over octaves of twice the cells each, -1 to 1. `gain`
// is each octave's strength relative to the one before.
float fractal(const Vec2& uv,
              const Cells& cells,
              int octaves,
              std::uint32_t seed = 0,
              float gain = 0.5f);

// Voronoi cells: distances are in cells, `id` is random per cell, 0 to 1.
struct Cellular
{
    // How close the point is to a cell's border, 0 on it.
    float border() const { return second - nearest; }

    float nearest = 0.f;
    float second = 0.f;
    float id = 0.f;
};

// `jitter` is how far the cells stray from a square grid, 0 to 1.
Cellular cellular(const Vec2& uv,
                  const Cells& cells,
                  std::uint32_t seed = 0,
                  float jitter = 1.f);

// Moves a coordinate about by up to `amount` of the texture's width and
// height, for less regular noise; what is read at the result still tiles.
Vec2 warp(const Vec2& uv,
          const Vec2& amount,
          const Cells& cells,
          int octaves = 2,
          std::uint32_t seed = 0);
} // namespace Avenger::Noise
