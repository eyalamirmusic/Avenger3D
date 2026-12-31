#include "Film/Core/Take.h"
#include "Film/Graphics/Graphic.h"
#include "Film/Timeline/TheAvenger.h"

#include <NanoTest/NanoTest.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <iostream>

using namespace nano;
using namespace Avenger;

namespace
{
constexpr auto isPureWhite = [](const Rgba& colour)
{ return colour.r > 0.99f && colour.g > 0.99f && colour.b > 0.99f; };

// Paints the time as a shade of grey, and counts how often.
Graphic counting(int& paints)
{
    return {.id = "test/counting",
            .paint = [&paints](double filmTime, Canvas& canvas)
            {
                auto grey = static_cast<float>(filmTime) * 0.1f;
                canvas.clear({grey, grey, grey, 1.f});
                ++paints;
            }};
}

void paintNothing(double, Canvas&) {}

int whitePixels(const Canvas& canvas)
{
    auto count = 0;

    for (int y = 0; y < canvas.getPixelHeight(); ++y)
        for (int x = 0; x < canvas.getPixelWidth(); ++x)
            count += isPureWhite(canvas.getPixel(x, y)) ? 1 : 0;

    return count;
}
} // namespace

AVENGER_GRAPHIC("test/unstamped", paintNothing)
AVENGER_GRAPHIC("test/stamped", paintNothing, [](double) { return 7; })

auto graphicRegistry = test("Graphics/areFoundByTheirId") = []
{
    const auto* plain = findGraphic("test/unstamped");
    const auto* stamped = findGraphic("test/stamped");

    check(plain != nullptr && !plain->stamp);
    check(stamped != nullptr && stamped->stamp && stamped->stamp(3.0) == 7);
    check(findGraphic("test/none") == nullptr);
};

auto graphicIdsAreUnique = test("Graphics/idsAreUniqueAndNoTakes") = []
{
    auto ids = graphicIds();

    check(std::adjacent_find(ids.begin(), ids.end()) == ids.end());

    for (const auto& id: ids)
        check(findTake(id) == nullptr);
};

auto graphicsOfTheFilm = test("Graphics/theFilmHasItsLogoAndEndCard") = []
{
    check(findGraphic("graphic/logo") != nullptr);
    check(findGraphic("graphic/end-card") != nullptr);

    for (const auto* id: {"graphic/logo", "graphic/end-card"})
        check(theAvenger().activePanels(graphicStart(id))[0].take == id);

    check(graphicStart("graphic/none") == 0.0);
};

auto unstampedPages = test("Graphics/withoutAStampEveryTimeIsPainted") = []
{
    auto paints = 0;
    auto page = GraphicPage {counting(paints)};

    check(page.update(1.0, 64, 36));
    check(!page.update(1.0, 64, 36));
    check(page.update(2.0, 64, 36));
    check(paints == 2);
    check(std::abs(page.getCanvas().getPixel(5, 5).r - 0.2f) < 0.01f);
};

auto stampedPages = test("Graphics/aStampSaysWhenToPaint") = []
{
    auto paints = 0;
    auto graphic = counting(paints);
    graphic.stamp = [](double filmTime)
    { return static_cast<std::int64_t>(filmTime); };
    auto page = GraphicPage {graphic};

    check(page.update(1.0, 64, 36));
    check(!page.update(1.9, 64, 36));
    check(page.update(2.1, 64, 36));
    check(page.update(1.5, 64, 36));
    check(paints == 3);

    // Another size is another picture.
    check(page.update(1.5, 128, 72));
    check(!page.update(1.6, 128, 72));
};

auto pageCanvas = test("Graphics/aPageIsTheDesignCanvasOnBlack") = []
{
    auto page = GraphicPage {{.id = "test/empty", .paint = paintNothing}};
    page.update(0.0, 1920, 1080);
    const auto& canvas = page.getCanvas();
    auto pixel = canvas.getPixel(100, 100);

    check(std::abs(canvas.getWidth() - 1280.f) < 0.01f);
    check(std::abs(canvas.getHeight() - 720.f) < 0.01f);
    check(pixel.r == 0.f && pixel.g == 0.f && pixel.b == 0.f && pixel.a == 1.f);
};

auto movingLogo = test("Graphics/theLogoFadesInAndGrows") = []
{
    auto start = graphicStart("graphic/logo");
    auto page = GraphicPage {*findGraphic("graphic/logo")};
    auto whiteAt = [&](double age)
    {
        page.update(start + age, 640, 360);
        return whitePixels(page.getCanvas());
    };

    check(whiteAt(0.0) == 0);
    auto young = whiteAt(0.22);
    auto grown = whiteAt(0.4);
    check(young > 0 && grown > young);
};

auto stillEndCard = test("Graphics/theEndCardIsPaintedOnce") = []
{
    // Once it stands still, 2.5 s after it appears.
    auto start = graphicStart("graphic/end-card") + 2.5;
    auto page = GraphicPage {*findGraphic("graphic/end-card")};
    auto clock = std::chrono::steady_clock {};
    auto before = clock.now();

    check(page.update(start, 1920, 1080));
    auto painted = clock.now();
    page.getCanvas().toBytes();
    auto converted = clock.now();

    using Milliseconds = std::chrono::duration<double, std::milli>;
    std::cout << "end card at 1920x1080: painted in "
              << Milliseconds {painted - before}.count() << " ms, to bytes in "
              << Milliseconds {converted - painted}.count() << " ms\n";

    check(!page.update(start + 12.0, 1920, 1080));
    check(!page.update(start + 21.4, 1920, 1080));

    // Another moment of its entrance, its background being painted already.
    before = clock.now();
    check(page.update(start - 2.1, 1920, 1080));
    std::cout << "end card while it moves: painted in "
              << Milliseconds {clock.now() - before}.count() << " ms\n";
};
