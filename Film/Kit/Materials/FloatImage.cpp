#include "Film/Kit/Materials/FloatImage.h"

#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <thread>
#include <vector>

namespace Avenger
{
namespace
{
std::uint8_t toByte(float value)
{
    return static_cast<std::uint8_t>(std::clamp(value, 0.f, 1.f) * 255.f + 0.5f);
}

float encodeSrgb(float linear)
{
    if (linear <= 0.0031308f)
        return linear * 12.92f;

    return 1.055f * std::pow(linear, 1.f / 2.4f) - 0.055f;
}

// Finer than 8 bits need, so that looking up is as good as computing.
const std::array<std::uint8_t, 16385>& srgbBytes()
{
    static const auto table = []
    {
        auto bytes = std::array<std::uint8_t, 16385> {};

        for (std::size_t i = 0; i < bytes.size(); ++i)
            bytes[i] = toByte(encodeSrgb(static_cast<float>(i) / 16384.f));

        return bytes;
    }();
    return table;
}

std::uint8_t toSrgbByte(float linear)
{
    auto index = std::clamp(linear, 0.f, 1.f) * 16384.f + 0.5f;
    return srgbBytes()[static_cast<std::size_t>(index)];
}

// A picture whose texels are what texel(x, y, bytes) writes, opaque unless it
// says otherwise.
template <typename Texel>
ImageData pack(int width, int height, const std::string& name, const Texel& texel)
{
    auto image = ImageData {};
    image.name = name;
    image.width = width;
    image.height = height;
    image.rgba.resize(width * height * 4, std::uint8_t {255});
    auto* bytes = image.rgba.data();

    forEachRow(height,
               [&](int y)
               {
                   for (int x = 0; x < width; ++x)
                       texel(x, y, bytes + (y * width + x) * 4);
               });
    return image;
}
} // namespace

void forEachRow(int rows, const std::function<void(int)>& work)
{
    auto cores = static_cast<int>(std::thread::hardware_concurrency());
    auto workers = std::clamp(rows / 32, 1, std::max(cores, 1));
    auto next = std::atomic<int> {0};

    auto run = [&]
    {
        constexpr auto batch = 8;

        for (auto first = next.fetch_add(batch); first < rows;
             first = next.fetch_add(batch))
            for (int row = first; row < std::min(first + batch, rows); ++row)
                work(row);
    };

    auto threads = std::vector<std::thread> {};

    for (int i = 1; i < workers; ++i)
        threads.emplace_back(run);

    run();

    for (auto& thread: threads)
        thread.join();
}

ColourImage normalsFromHeight(const FloatImage& heights,
                              const Vec2& size,
                              float strength,
                              Edges edges)
{
    auto width = heights.width;
    auto height = heights.height;
    auto normals = ColourImage {width, height};
    auto perMetreX = strength * static_cast<float>(width) / size.x;
    auto perMetreY = strength * static_cast<float>(height) / size.y;

    auto neighbour = [edges](int index, int count)
    {
        if (edges == Edges::Clamp)
            return std::clamp(index, 0, count - 1);

        return (index + count) % count;
    };

    auto slopeBetween = [edges](float before, float after, int index, int count)
    {
        auto isEnd = index == 0 || index == count - 1;
        auto steps = edges == Edges::Clamp && isEnd ? 1.f : 2.f;
        return (after - before) / steps;
    };

    forEachRow(height,
               [&](int y)
               {
                   auto above = neighbour(y - 1, height);
                   auto below = neighbour(y + 1, height);

                   for (int x = 0; x < width; ++x)
                   {
                       auto left = heights.at(neighbour(x - 1, width), y);
                       auto right = heights.at(neighbour(x + 1, width), y);
                       auto alongX = slopeBetween(left, right, x, width);
                       auto alongY = slopeBetween(
                           heights.at(x, above), heights.at(x, below), y, height);
                       normals.at(x, y) = normalize(
                           Vec3 {-alongX * perMetreX, -alongY * perMetreY, 1.f});
                   }
               });
    return normals;
}

ColourRamp::ColourRamp(std::initializer_list<Stop> stopsToUse)
{
    for (const auto& stop: stopsToUse)
        stops.add(stop);
}

Vec3 ColourRamp::at(float position) const
{
    if (stops.empty())
        return {};

    if (position <= stops[0].position)
        return stops[0].colour;

    for (int i = 1; i < stops.size(); ++i)
        if (position < stops[i].position)
            return lerp(stops[i - 1].colour,
                        stops[i].colour,
                        smoothStep(stops[i - 1].position, stops[i].position, position));

    return stops.back().colour;
}

float luminance(const Vec3& colour)
{
    return dot(colour, Vec3 {0.2126f, 0.7152f, 0.0722f});
}

ImageData packColour(const ColourImage& linear, const std::string& name)
{
    return pack(linear.width,
                linear.height,
                name,
                [&](int x, int y, std::uint8_t* bytes)
                {
                    const auto& colour = linear.at(x, y);
                    bytes[0] = toSrgbByte(colour.x);
                    bytes[1] = toSrgbByte(colour.y);
                    bytes[2] = toSrgbByte(colour.z);
                });
}

ImageData packSurface(const FloatImage& occlusion,
                      const FloatImage& roughness,
                      const FloatImage& metalness,
                      const std::string& name)
{
    return pack(roughness.width,
                roughness.height,
                name,
                [&](int x, int y, std::uint8_t* bytes)
                {
                    bytes[0] = toByte(occlusion.at(x, y));
                    bytes[1] = toByte(roughness.at(x, y));
                    bytes[2] = toByte(metalness.at(x, y));
                });
}

ImageData packNormals(const ColourImage& normals, const std::string& name)
{
    return pack(normals.width,
                normals.height,
                name,
                [&](int x, int y, std::uint8_t* bytes)
                {
                    const auto& normal = normals.at(x, y);
                    bytes[0] = toByte(normal.x * 0.5f + 0.5f);
                    bytes[1] = toByte(normal.y * 0.5f + 0.5f);
                    bytes[2] = toByte(normal.z * 0.5f + 0.5f);
                });
}

float decodeSrgb(float encoded)
{
    if (encoded <= 0.04045f)
        return encoded / 12.92f;

    return std::pow((encoded + 0.055f) / 1.055f, 2.4f);
}
} // namespace Avenger
