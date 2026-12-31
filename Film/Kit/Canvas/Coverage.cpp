#include "Film/Kit/Canvas/Coverage.h"

#include <algorithm>
#include <cmath>

namespace Avenger
{
using EACPModels::Vec2;

namespace
{
// Collects, for the part of an edge inside one pixel row, by how much each
// pixel's cover differs from its left neighbour's. `cells` is one longer than
// the row.
void addEdgeInRow(std::vector<float>& cells,
                  int width,
                  float x0,
                  float x1,
                  float signedHeight)
{
    auto limit = static_cast<float>(width);
    auto low = std::min(x0, x1);
    auto high = std::max(x0, x1);

    if (low >= limit)
        return;

    if (high <= 0.f)
    {
        cells[0] += signedHeight;
        return;
    }

    // An edge that leaves the row's sides is cut there; the outer parts are
    // upright edges at the sides.
    if (low < 0.f || high > limit)
    {
        auto perUnit = signedHeight / (high - low);

        if (low < 0.f)
            cells[0] += -low * perUnit;

        auto inLow = std::max(low, 0.f);
        auto inHigh = std::min(high, limit);
        addEdgeInRow(cells, width, inLow, inHigh, (inHigh - inLow) * perUnit);
        return;
    }

    auto first = std::min(static_cast<int>(low), width - 1);
    auto last = std::min(static_cast<int>(high), width - 1);

    if (first == last)
    {
        auto middle = (low + high) * 0.5f - static_cast<float>(first);
        cells[static_cast<std::size_t>(first)] += signedHeight * (1.f - middle);
        cells[static_cast<std::size_t>(first) + 1] += signedHeight * middle;
        return;
    }

    auto perPixel = signedHeight / (high - low);

    for (int x = first; x <= last; ++x)
    {
        auto from = std::max(low, static_cast<float>(x));
        auto to = std::min(high, static_cast<float>(x + 1));
        auto part = (to - from) * perPixel;
        auto middle = (from + to) * 0.5f - static_cast<float>(x);
        cells[static_cast<std::size_t>(x)] += part * (1.f - middle);
        cells[static_cast<std::size_t>(x) + 1] += part * middle;
    }
}

std::vector<float> gaussianKernel(float sigma)
{
    auto radius = std::max(1, static_cast<int>(std::ceil(sigma * 3.f)));
    auto kernel = std::vector<float>(static_cast<std::size_t>(radius) + 1);
    auto sum = 0.f;

    for (int i = 0; i <= radius; ++i)
    {
        auto x = static_cast<float>(i) / sigma;
        auto weight = std::exp(-0.5f * x * x);
        kernel[static_cast<std::size_t>(i)] = weight;
        sum += i == 0 ? weight : 2.f * weight;
    }

    for (auto& weight: kernel)
        weight /= sum;

    return kernel;
}

class LineBlur
{
public:
    LineBlur(int lengthToUse, float sigma, BlurEdges edgesToUse)
        : length(lengthToUse)
        , edges(edgesToUse)
    {
        // Three averages in a row come close to a Gaussian, but only once they
        // are a few pixels wide.
        if (sigma >= 3.f)
            box = std::max(
                1, static_cast<int>(std::lround((std::sqrt(4.f * sigma * sigma + 1.f) - 1.f) * 0.5f)));
        else
            kernel = gaussianKernel(sigma);

        margin = box > 0 ? box : static_cast<int>(kernel.size()) - 1;
        padded.resize(static_cast<std::size_t>(length + 2 * margin));
    }

    void apply(float* line)
    {
        if (box > 0)
            for (int pass = 0; pass < 3; ++pass)
                average(line);
        else
            convolve(line);
    }

private:
    void pad(const float* line)
    {
        auto before = edges == BlurEdges::Empty ? 0.f : line[0];
        auto after = edges == BlurEdges::Empty ? 0.f : line[length - 1];
        std::fill_n(padded.begin(), margin, before);
        std::copy_n(line, length, padded.begin() + margin);
        std::fill_n(padded.begin() + margin + length, margin, after);
    }

    void average(float* line)
    {
        pad(line);
        auto sum = 0.0;

        for (int i = 0; i < 2 * box; ++i)
            sum += padded[static_cast<std::size_t>(i)];

        for (int i = 0; i < length; ++i)
        {
            sum += padded[static_cast<std::size_t>(i + 2 * box)];
            line[i] = std::max(0.f, static_cast<float>(sum / (2 * box + 1)));
            sum -= padded[static_cast<std::size_t>(i)];
        }
    }

    void convolve(float* line)
    {
        pad(line);

        for (int i = 0; i < length; ++i)
        {
            const auto* centre = padded.data() + i + margin;
            auto sum = centre[0] * kernel[0];

            for (int k = 1; k <= margin; ++k)
                sum += (centre[-k] + centre[k]) * kernel[static_cast<std::size_t>(k)];

            line[i] = sum;
        }
    }

    int length = 0;
    BlurEdges edges = BlurEdges::Empty;
    int box = 0;
    int margin = 0;
    std::vector<float> kernel;
    std::vector<float> padded;
};

std::vector<float> transposed(const std::vector<float>& values, int width, int height)
{
    constexpr auto block = 32;
    auto result = std::vector<float>(values.size());

    for (int top = 0; top < height; top += block)
        for (int left = 0; left < width; left += block)
            for (int y = top; y < std::min(top + block, height); ++y)
                for (int x = left; x < std::min(left + block, width); ++x)
                    result[static_cast<std::size_t>(x) * static_cast<std::size_t>(height)
                           + static_cast<std::size_t>(y)] =
                        values[static_cast<std::size_t>(y) * static_cast<std::size_t>(width)
                               + static_cast<std::size_t>(x)];

    return result;
}
} // namespace

CoverageMask::CoverageMask(int leftToUse, int topToUse, int widthToUse, int heightToUse)
    : left(leftToUse)
    , top(topToUse)
    , width(std::max(widthToUse, 0))
    , height(std::max(heightToUse, 0))
    , values(static_cast<std::size_t>(width) * static_cast<std::size_t>(height))
{
}

CoverageMask CoverageMask::around(const Outlines& outlines,
                                  float margin,
                                  int canvasWidth,
                                  int canvasHeight)
{
    auto low = Vec2 {1e9f, 1e9f};
    auto high = Vec2 {-1e9f, -1e9f};

    for (const auto& outline: outlines)
        for (const auto& point: outline)
        {
            low = {std::min(low.x, point.x), std::min(low.y, point.y)};
            high = {std::max(high.x, point.x), std::max(high.y, point.y)};
        }

    if (low.x > high.x)
        return {};

    auto cut = [](float value, int limit)
    { return static_cast<int>(std::clamp(value, 0.f, static_cast<float>(limit))); };

    auto left = cut(std::floor(low.x - margin), canvasWidth);
    auto top = cut(std::floor(low.y - margin), canvasHeight);
    auto right = cut(std::ceil(high.x + margin), canvasWidth);
    auto bottom = cut(std::ceil(high.y + margin), canvasHeight);
    return {left, top, right - left, bottom - top};
}

void CoverageMask::addPieces(const Outlines& outlines)
{
    auto isClockwise = [](const Points& points)
    {
        auto area = 0.f;

        for (auto i = std::size_t {0}; i < points.size(); ++i)
        {
            auto a = points[i] - points[0];
            auto b = points[(i + 1) % points.size()] - points[0];
            area += a.x * b.y - b.x * a.y;
        }

        return area > 0.f;
    };

    for (auto i = std::size_t {0}; i < outlines.size();)
    {
        auto piece = Outlines {outlines[i]};
        auto outer = isClockwise(outlines[i]);

        for (++i; i < outlines.size() && isClockwise(outlines[i]) != outer; ++i)
            piece.push_back(outlines[i]);

        // Only as much of the mask as the piece takes up.
        auto part = around(piece, 0.f, left + width, top + height);
        part.addFill(piece);

        for (int y = 0; y < part.height; ++y)
        {
            auto target = part.top + y - top;

            if (target < 0)
                continue;

            for (int x = std::max(0, left - part.left); x < part.width; ++x)
            {
                auto& cover = row(target)[part.left + x - left];
                cover = std::max(cover, part.row(y)[x]);
            }
        }
    }
}

void CoverageMask::addFill(const Outlines& outlines)
{
    if (isEmpty())
        return;

    // The differences between neighbours, for the rows that have any.
    auto stride = static_cast<std::size_t>(width) + 1;
    auto rows = std::vector<std::vector<float>>(static_cast<std::size_t>(height));
    auto bottomEdge = static_cast<float>(height);

    for (const auto& outline: outlines)
    {
        for (auto i = std::size_t {0}; i < outline.size(); ++i)
        {
            auto from = outline[i];
            auto to = outline[(i + 1) % outline.size()];
            from.x -= static_cast<float>(left);
            to.x -= static_cast<float>(left);
            from.y -= static_cast<float>(top);
            to.y -= static_cast<float>(top);

            if (from.y == to.y)
                continue;

            auto sign = from.y < to.y ? 1.f : -1.f;

            if (sign < 0.f)
                std::swap(from, to);

            if (to.y <= 0.f || from.y >= bottomEdge)
                continue;

            auto slope = (to.x - from.x) / (to.y - from.y);
            auto xAt = [&](float y)
            { return y >= to.y ? to.x : from.x + (y - from.y) * slope; };
            auto start = std::max(from.y, 0.f);
            auto end = std::min(to.y, bottomEdge);

            for (int y = static_cast<int>(start);
                 y < height && static_cast<float>(y) < end;
                 ++y)
            {
                auto y0 = std::max(start, static_cast<float>(y));
                auto y1 = std::min(end, static_cast<float>(y + 1));
                auto& cells = rows[static_cast<std::size_t>(y)];

                if (cells.empty())
                    cells.resize(stride);

                addEdgeInRow(cells, width, xAt(y0), xAt(y1), sign * (y1 - y0));
            }
        }
    }

    for (int y = 0; y < height; ++y)
    {
        const auto& cells = rows[static_cast<std::size_t>(y)];

        if (cells.empty())
            continue;

        auto* line = row(y);
        auto sum = 0.f;

        for (int x = 0; x < width; ++x)
        {
            sum += cells[static_cast<std::size_t>(x)];
            auto cover = std::min(std::abs(sum), 1.f);

            // Rounding errors would show as faint lines and near misses.
            if (cover < 1e-3f)
                cover = 0.f;
            else if (cover > 0.999f)
                cover = 1.f;

            line[x] = std::max(line[x], cover);
        }
    }
}

void CoverageMask::addSegment(Vec2 from, Vec2 to, float radius)
{
    from.x -= static_cast<float>(left) + 0.5f;
    to.x -= static_cast<float>(left) + 0.5f;
    from.y -= static_cast<float>(top) + 0.5f;
    to.y -= static_cast<float>(top) + 0.5f;

    auto along = to - from;
    auto lengthSquared = along.x * along.x + along.y * along.y;
    auto reach = radius + 0.5f;
    auto thinness = std::min(1.f, 2.f * radius);
    auto firstRow = std::max(0, static_cast<int>(std::ceil(std::min(from.y, to.y) - reach)));
    auto lastRow =
        std::min(height - 1, static_cast<int>(std::floor(std::max(from.y, to.y) + reach)));

    for (int y = firstRow; y <= lastRow; ++y)
    {
        // Only the stretch of the line within reach of this row matters.
        auto rowY = static_cast<float>(y);
        auto t0 = 0.f;
        auto t1 = 1.f;

        if (std::abs(along.y) > 1e-6f)
        {
            auto a = (rowY - reach - from.y) / along.y;
            auto b = (rowY + reach - from.y) / along.y;
            t0 = std::clamp(std::min(a, b), 0.f, 1.f);
            t1 = std::clamp(std::max(a, b), 0.f, 1.f);
        }

        auto xa = from.x + along.x * t0;
        auto xb = from.x + along.x * t1;
        auto firstX = static_cast<int>(
            std::ceil(std::clamp(std::min(xa, xb) - reach, 0.f, static_cast<float>(width))));
        auto lastX = static_cast<int>(std::floor(
            std::clamp(std::max(xa, xb) + reach, -1.f, static_cast<float>(width - 1))));
        auto* line = row(y);

        for (int x = firstX; x <= lastX; ++x)
        {
            auto dx = static_cast<float>(x) - from.x;
            auto dy = rowY - from.y;
            auto t = lengthSquared > 0.f
                         ? std::clamp((dx * along.x + dy * along.y) / lengthSquared, 0.f, 1.f)
                         : 0.f;
            dx -= along.x * t;
            dy -= along.y * t;
            auto distance = std::sqrt(dx * dx + dy * dy);
            auto cover = std::min(reach - distance, thinness);
            line[x] = std::max(line[x], cover);
        }
    }
}

void CoverageMask::addStroke(const Points& points, float strokeWidth, bool closed)
{
    if (isEmpty() || points.empty() || strokeWidth <= 0.f)
        return;

    auto radius = strokeWidth * 0.5f;

    if (points.size() == 1)
        addSegment(points[0], points[0], radius);

    for (auto i = std::size_t {1}; i < points.size(); ++i)
        addSegment(points[i - 1], points[i], radius);

    if (closed)
        addSegment(points.back(), points.front(), radius);
}

void CoverageMask::cutOut(const CoverageMask& other)
{
    for (auto i = std::size_t {0}; i < values.size(); ++i)
        values[i] = std::max(0.f, values[i] - other.values[i]);
}

void CoverageMask::blur(float sigma)
{
    gaussianBlur(values, width, height, sigma, BlurEdges::Empty);
}

void gaussianBlur(std::vector<float>& values,
                  int width,
                  int height,
                  float sigma,
                  BlurEdges edges)
{
    if (sigma < 0.05f || width <= 0 || height <= 0)
        return;

    auto alongRows = LineBlur {width, sigma, edges};

    for (int y = 0; y < height; ++y)
        alongRows.apply(values.data()
                        + static_cast<std::size_t>(y) * static_cast<std::size_t>(width));

    auto turned = transposed(values, width, height);
    auto alongColumns = LineBlur {height, sigma, edges};

    for (int x = 0; x < width; ++x)
        alongColumns.apply(turned.data()
                           + static_cast<std::size_t>(x) * static_cast<std::size_t>(height));

    values = transposed(turned, height, width);
}
} // namespace Avenger
