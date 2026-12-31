#include "Film/Graphics/Outline.h"

#include <algorithm>
#include <charconv>
#include <cmath>

namespace Avenger
{
namespace
{
constexpr auto stepsPerCurve = 8;

class PathReader
{
public:
    PathReader(std::string_view textToRead, float unitToUse)
        : text(textToRead)
        , unit(unitToUse)
    {
    }

    // The next letter, or 0 at the end.
    char command()
    {
        skipSpace();

        if (text.empty())
            return 0;

        auto letter = text.front();
        text.remove_prefix(1);
        return letter;
    }

    Vec2 point()
    {
        auto x = number();
        auto y = number();
        return {x, y};
    }

private:
    void skipSpace()
    {
        while (!text.empty() && (text.front() == ' ' || text.front() == '\n'))
            text.remove_prefix(1);
    }

    float number()
    {
        skipSpace();
        auto value = 0;
        const auto* end = text.data() + text.size();
        auto result = std::from_chars(text.data(), end, value);
        text.remove_prefix(static_cast<std::size_t>(result.ptr - text.data()));
        return static_cast<float>(value) * unit;
    }

    std::string_view text;
    float unit = 1.f;
};

void addCurve(Points& loop, Vec2 b, Vec2 c, Vec2 d)
{
    auto a = loop.back();

    for (int step = 1; step <= stepsPerCurve; ++step)
    {
        auto t = static_cast<float>(step) / stepsPerCurve;
        auto s = 1.f - t;
        loop.push_back(a * (s * s * s) + b * (3.f * s * s * t) + c * (3.f * s * t * t)
                       + d * (t * t * t));
    }
}

// The last key at or before the time; there must be one after it.
std::size_t spanAt(const Keys& keys, double time)
{
    auto next = std::upper_bound(keys.begin(),
                                 keys.end(),
                                 time,
                                 [](double value, const Key& key)
                                 { return value < key.time; });
    return static_cast<std::size_t>(next - keys.begin()) - 1;
}

float slope(const Key& from, const Key& to)
{
    return (to.value - from.value) / static_cast<float>(to.time - from.time);
}

// The curve's direction in a key: flat at the ends and where it turns.
float directionAt(const Keys& keys, std::size_t index)
{
    if (index == 0 || index + 1 == keys.size())
        return 0.f;

    auto before = slope(keys[index - 1], keys[index]);
    auto after = slope(keys[index], keys[index + 1]);
    return before * after <= 0.f ? 0.f : 2.f * before * after / (before + after);
}
} // namespace

Outlines parseOutlines(std::string_view path, float unit)
{
    auto reader = PathReader {path, unit};
    auto loops = Outlines {};

    while (auto command = reader.command())
    {
        if (command == 'M')
        {
            loops.push_back({reader.point()});
            continue;
        }

        if (loops.empty())
            break;

        auto& loop = loops.back();
        auto start = loop.back();

        if (command == 'l')
        {
            loop.push_back(start + reader.point());
        }
        else if (command == 'c')
        {
            auto b = start + reader.point();
            auto c = start + reader.point();
            addCurve(loop, b, c, start + reader.point());
        }
        else
        {
            break;
        }
    }

    return loops;
}

Points joinedLoops(const Outlines& loops)
{
    auto joined = Points {};

    for (const auto& loop: loops)
    {
        if (loop.empty())
            continue;

        joined.insert(joined.end(), loop.begin(), loop.end());
        joined.push_back(loop.front());
    }

    // Back the way it came, from each loop's start to the one before.
    for (auto loop = loops.rbegin(); loop != loops.rend(); ++loop)
        if (!loop->empty())
            joined.push_back(loop->front());

    return joined;
}

float signedArea(const Points& loop)
{
    auto sum = 0.f;

    for (auto i = std::size_t {0}; i < loop.size(); ++i)
    {
        auto from = loop[i];
        auto to = loop[(i + 1) % loop.size()];
        sum += from.x * to.y - to.x * from.y;
    }

    return sum * 0.5f;
}

float linearAt(const Keys& keys, double time)
{
    if (time <= keys.front().time)
        return keys.front().value;

    if (time >= keys.back().time)
        return keys.back().value;

    const auto& from = keys[spanAt(keys, time)];
    const auto& to = keys[spanAt(keys, time) + 1];
    return from.value + slope(from, to) * static_cast<float>(time - from.time);
}

float smoothAt(const Keys& keys, double time)
{
    if (time <= keys.front().time)
        return keys.front().value;

    if (time >= keys.back().time)
        return keys.back().value;

    auto index = spanAt(keys, time);
    const auto& from = keys[index];
    const auto& to = keys[index + 1];
    auto length = static_cast<float>(to.time - from.time);
    auto t = static_cast<float>(time - from.time) / length;
    auto s = 1.f - t;

    return from.value * (1.f + 2.f * t) * s * s
           + to.value * (1.f + 2.f * s) * t * t
           + length * t * s
                 * (directionAt(keys, index) * s - directionAt(keys, index + 1) * t);
}
} // namespace Avenger
