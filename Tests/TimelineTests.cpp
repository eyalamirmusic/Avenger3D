#include "Film/Timeline/FilmBuilder.h"
#include "Film/Timeline/TheAvenger.h"

#include <NanoTest/NanoTest.h>

#include <algorithm>
#include <cmath>
#include <set>
#include <string>
#include <vector>

using namespace nano;
using namespace Avenger;

namespace
{
constexpr auto left = PanelRect {10, 10, 600, 700};
constexpr auto right = PanelRect {640, 10, 600, 700};

bool near(double a, double b)
{
    return std::abs(a - b) < 1e-4;
}

bool sameRect(const PanelRect& a, const PanelRect& b)
{
    return a.isCloseTo(b, 0.f);
}

bool sameCrop(const CropWindow& a, const CropWindow& b)
{
    return near(a.centreX, b.centreX) && near(a.centreY, b.centreY)
           && near(a.width, b.width) && near(a.height, b.height);
}

Film twoShots(const Panel& before, const Panel& after)
{
    return Film {{{.number = 1, .start = 0.0, .end = 1.0, .panels = {before}},
                  {.number = 2, .start = 1.0, .end = 2.0, .panels = {after}}}};
}

bool keepsKey(const Panel& before, const Panel& after)
{
    auto film = twoShots(before, after);
    return film.activePanels(0.5)[0].key == film.activePanels(1.5)[0].key;
}

// Exactly one problem, and it says what is wrong.
bool reportsOnly(const Film& film, const std::string& text)
{
    auto problems = film.validate();
    return problems.size() == 1 && problems[0].find(text) != std::string::npos;
}

bool reportsPanel(const Panel& panel, const std::string& text)
{
    return reportsOnly(
        Film {{{.number = 1, .start = 0.0, .end = 1.0, .panels = {panel}}}},
        text);
}

Film timed(int secondNumber, double secondStart)
{
    auto film = FilmBuilder {};
    film.shot(5, 0.0, 1.0).panel(left, "a");
    film.shot(secondNumber, secondStart, 3.0).panel(left, "a");
    return film.build();
}

// The first part of a numbered shot of the real film.
const Shot& realShot(int number)
{
    const auto& shots = theAvenger().shots();
    return *std::find_if(shots.begin(),
                         shots.end(),
                         [&](const Shot& shot) { return shot.number == number; });
}
} // namespace

auto shotBoundaries = test("Timeline/shotStartIsInclusiveAndEndExclusive") = []
{
    auto film = twoShots({left, "a"}, {left, "b"});

    check(film.duration() == 2.0);
    check(film.shotAt(0.0).number == 1);
    check(film.shotAt(0.999).number == 1);
    check(film.shotAt(1.0).number == 2);
    check(film.shotAt(1.999).number == 2);
};

auto shotClamping = test("Timeline/timesOutsideTheFilmAreClamped") = []
{
    auto film = twoShots({left, "a"}, {left, "b"});

    check(film.shotAt(-1.0).number == 1);
    check(film.shotAt(2.0).number == 2);
    check(film.shotAt(100.0).number == 2);
    check(film.activePanels(2.0).size() == 1);
};

auto emptyFilm = test("Timeline/anEmptyFilmShowsNothing") = []
{
    auto film = Film {};

    check(film.duration() == 0.0);
    check(film.activePanels(0.0).empty());
    check(reportsOnly(film, "no shots"));
};

auto fades = test("Timeline/fadesScaleThePanelOpacity") = []
{
    auto builder = FilmBuilder {};
    builder.shot(1, 0.0, 10.0)
        .fadeIn(2.0)
        .fadeOut(4.0)
        .panel(left, "a")
        .panel(right, "b", {.opacity = 0.5f});
    auto film = builder.build();

    auto opacity = [&](double time, int panel)
    { return film.activePanels(time)[panel].opacity; };

    check(near(opacity(-1.0, 0), 0.0));
    check(near(opacity(0.0, 0), 0.0));
    check(near(opacity(1.0, 0), 0.5));
    check(near(opacity(1.0, 1), 0.25));
    check(near(opacity(5.0, 0), 1.0));
    check(near(opacity(5.0, 1), 0.5));
    check(near(opacity(9.0, 0), 0.25));
    check(near(opacity(10.0, 0), 0.0));
};

auto panelContents = test("Timeline/panelsKeepTheirOrderAndContents") = []
{
    auto builder = FilmBuilder {};
    builder.shot(1, 0.0, 1.0)
        .panel({0, 0, 1280, 720}, "under")
        .panel({640, 360, 320, 180}, "over", {.quarterTurns = 1});
    auto panels = builder.build().activePanels(0.5);

    check(panels.size() == 2);
    check(panels[0].take == "under");
    check(panels[1].take == "over");
    check(panels[0].quarterTurns == 0);
    check(panels[1].quarterTurns == 1);
    check(panels[0].key != panels[1].key);
    check(near(panels[1].rect.x, 0.5));
    check(near(panels[1].rect.y, 0.5));
    check(near(panels[1].rect.w, 0.25));
    check(near(panels[1].rect.h, 0.25));
};

auto keyKept = test("Timeline/aPanelThatPlaysOnKeepsItsKey") = []
{
    auto builder = FilmBuilder {};
    builder.shot(1, 0.0, 1.0).panel(left, "a").panel(right, "b");
    builder.shot(2, 1.0, 2.0).panel(right, "b").panel(left, "c");
    builder.shot(3, 2.0, 3.0).panel(left, "a").panel(right, "b");
    auto film = builder.build();

    auto first = film.activePanels(0.5);
    auto second = film.activePanels(1.5);
    auto third = film.activePanels(2.5);

    // "b" plays through all three, whatever its place in the list.
    check(second[0].key == first[1].key);
    check(third[1].key == first[1].key);

    // "a" comes back after being away, which is a new run.
    check(third[0].key != first[0].key);
    check(second[1].key != first[0].key);
};

auto nextCut = test("Timeline/theNextCutIsWhereAPanelIsNew") = []
{
    auto builder = FilmBuilder {};
    builder.shot(1, 0.0, 1.0).panel(left, "a").panel(right, "b");
    builder.shot(2, 1.0, 2.0).panel(right, "b");
    builder.shot(3, 2.0, 3.0).panel(right, "b").panel(left, "a");
    builder.shot(4, 3.0, 4.0).panel(right, "c");
    auto film = builder.build();

    // At 1 s a panel only goes away.
    check(film.nextCutAfter(0.0) == 2.0);
    check(film.nextCutAfter(1.0) == 2.0);
    check(film.nextCutAfter(1.999) == 2.0);
    check(film.nextCutAfter(2.0) == 3.0);
    check(film.nextCutAfter(-5.0) == 2.0);
    check(!film.nextCutAfter(3.0));
    check(!film.nextCutAfter(100.0));
    check(!Film {}.nextCutAfter(0.0));
};

auto realCuts = test("Timeline/theAvengersCutsEachBringANewPanel") = []
{
    const auto& film = theAvenger();
    auto time = 0.0;

    while (auto cut = film.nextCutAfter(time))
    {
        auto before = film.activePanels(*cut - 0.001);
        auto isNew = [&before](const ActivePanel& panel)
        {
            return std::ranges::none_of(before,
                                        [&panel](const ActivePanel& earlier)
                                        { return earlier.key == panel.key; });
        };

        check(*cut > time);
        check(std::ranges::any_of(film.activePanels(*cut), isNew));
        time = *cut;
    }

    check(near(time, 172.76));
};

auto keyRenewed = test("Timeline/aPanelThatChangesGetsANewKey") = []
{
    check(keepsKey({left, "a"}, {left, "a"}));
    check(keepsKey({left, "a"}, {{13, 7, 603, 697}, "a"}));
    check(!keepsKey({left, "a"}, {{14, 10, 600, 700}, "a"}));
    check(!keepsKey({left, "a"}, {left, "b"}));

    check(!keepsKey({left, "a"}, {left, "a", 1}));
    check(!keepsKey({left, "a"}, {.rect = left, .take = "a", .mirror = true}));
    check(!keepsKey({left, "a"}, {.rect = left, .take = "a", .zoom = 1.5f}));
    check(!keepsKey({left, "a"}, {.rect = left, .take = "a", .panX = 0.1f}));
    check(!keepsKey({left, "a"}, {.rect = left, .take = "a", .panY = 0.1f}));
};

auto cropFits = test("Timeline/cropWindowIsTheLargestOfThePanelsAspect") = []
{
    // 16:9 shows the whole native frame.
    check(sameCrop(cropWindow({{0, 0, 640, 360}, "a"}), {0.5f, 0.5f, 1.f, 1.f}));

    // Square: full height. Twice as wide as 16:9: full width.
    check(sameCrop(cropWindow({{0, 0, 360, 360}, "a"}),
                   {0.5f, 0.5f, 0.5625f, 1.f}));
    check(sameCrop(cropWindow({{0, 0, 1280, 360}, "a"}),
                   {0.5f, 0.5f, 1.f, 0.5f}));
};

auto cropTurns = test("Timeline/cropWindowSwapsItsAspectOnOddQuarterTurns") = []
{
    constexpr auto upright = PanelRect {0, 0, 360, 640};
    auto whole = CropWindow {0.5f, 0.5f, 1.f, 1.f};
    auto strip = CropWindow {0.5f, 0.5f, 0.31640625f, 1.f};

    check(sameCrop(cropWindow({upright, "a", 0}), strip));
    check(sameCrop(cropWindow({upright, "a", 1}), whole));
    check(sameCrop(cropWindow({upright, "a", 2}), strip));
    check(sameCrop(cropWindow({upright, "a", 3}), whole));
};

auto cropMoves = test("Timeline/cropWindowZoomsAboutItsCentreThenPans") = []
{
    auto panel = Panel {.rect = {0, 0, 640, 360},
                        .take = "a",
                        .zoom = 2.f,
                        .panX = 0.25f,
                        .panY = -0.1f};

    check(sameCrop(cropWindow(panel), {0.75f, 0.4f, 0.5f, 0.5f}));
    check(cropWindow(panel).isInsideFrame());

    panel.panX = 0.3f;
    check(!cropWindow(panel).isInsideFrame());

    // Mirroring happens to the window's picture, so it moves nothing.
    panel.panX = 0.25f;
    panel.mirror = true;
    check(sameCrop(cropWindow(panel), {0.75f, 0.4f, 0.5f, 0.5f}));
};

auto framingCarried = test("Timeline/activePanelsCarryTheFraming") = []
{
    auto builder = FilmBuilder {};
    builder.shot(1, 0.0, 1.0)
        .panel({0, 0, 640, 360},
               "a",
               {.quarterTurns = 2,
                .mirror = true,
                .zoom = 2.f,
                .panX = 0.25f,
                .panY = -0.1f});
    auto film = builder.build();
    auto panel = film.activePanels(0.5)[0];

    check(film.validate().empty());
    check(panel.quarterTurns == 2);
    check(panel.mirror);
    check(panel.zoom == 2.f);
    check(panel.panX == 0.25f);
    check(panel.panY == -0.1f);
    check(sameCrop(panel.crop, {0.75f, 0.4f, 0.5f, 0.5f}));
};

auto keyUnique = test("Timeline/onePanelHandsItsKeyToOneOther") = []
{
    auto builder = FilmBuilder {};
    builder.shot(1, 0.0, 1.0).panel(left, "a");
    builder.shot(2, 1.0, 2.0).panel(left, "a").panel(left, "a");
    auto film = builder.build();

    auto panels = film.activePanels(1.5);
    check(panels[0].key == film.activePanels(0.5)[0].key);
    check(panels[1].key != panels[0].key);
};

auto validatesTimes = test("Timeline/validateReportsBadTimesAndNumbers") = []
{
    check(timed(6, 1.0).validate().empty());
    check(reportsOnly(timed(6, 1.5), "gap"));
    check(reportsOnly(timed(6, 0.5), "overlap"));
    check(reportsOnly(timed(5, 1.0), "duplicate"));
    check(reportsOnly(timed(4, 1.0), "comes after"));

    auto late = FilmBuilder {};
    late.shot(1, 1.0, 2.0).panel(left, "a");
    check(reportsOnly(late.build(), "starts at"));

    auto backwards = FilmBuilder {};
    backwards.shot(1, 0.0, 0.0).panel(left, "a");
    check(reportsOnly(backwards.build(), "ends at"));

    auto badFade = FilmBuilder {};
    badFade.shot(1, 0.0, 1.0).fadeIn(-1.0).panel(left, "a");
    check(reportsOnly(badFade.build(), "fade"));
};

auto shotParts = test("Timeline/aShotCanBeWrittenInParts") = []
{
    auto builder = FilmBuilder {};
    builder.shot(5, 0.0, 1.0).part(1).panel(left, "a").panel(right, "b");
    builder.shot(5, 1.0, 2.0).part(2).panel(left, "a").panel(right, "c");
    builder.shot(6, 2.0, 3.0).panel(left, "a").panel(right, "c");
    auto film = builder.build();

    check(film.validate().empty());
    check(film.shotAt(0.5).part == 1);
    check(film.shotAt(1.5).number == 5);
    check(film.shotAt(1.5).part == 2);
    check(film.shotAt(2.5).part == 1);

    // "a" plays through the split, "b" is cut there.
    auto first = film.activePanels(0.5);
    auto second = film.activePanels(1.5);
    check(second[0].key == first[0].key);
    check(second[1].key != first[1].key);
};

auto validatesParts = test("Timeline/validateReportsBadParts") = []
{
    auto parts = [](int secondNumber, int firstPart, int secondPart)
    {
        auto film = FilmBuilder {};
        film.shot(5, 0.0, 1.0).part(firstPart).panel(left, "a");
        film.shot(secondNumber, 1.0, 2.0).part(secondPart).panel(left, "a");
        return film.build();
    };

    check(parts(5, 1, 2).validate().empty());
    check(parts(6, 1, 1).validate().empty());
    check(reportsOnly(parts(5, 1, 1), "duplicate"));
    check(reportsOnly(parts(5, 1, 3), "out of order"));
    check(reportsOnly(parts(6, 1, 2), "no part 1"));
    check(reportsOnly(parts(5, 2, 3), "no part 1"));
    check(reportsOnly(parts(4, 1, 2), "comes after"));
};

auto validatesPanels =test("Timeline/validateReportsBadPanels") = []
{
    check(reportsPanel({{-1, 0, 100, 100}, "a"}, "outside"));
    check(reportsPanel({{1200, 0, 100, 100}, "a"}, "outside"));
    check(reportsPanel({{0, 700, 100, 100}, "a"}, "outside"));
    check(reportsPanel({{0, 0, 0, 100}, "a"}, "not positive"));
    check(reportsPanel({{0, 0, 100, -5}, "a"}, "not positive"));
    check(reportsPanel({left, ""}, "no take"));
    check(reportsPanel({left, "a", 4}, "quarterTurns"));
    check(reportsPanel({left, "a", -1}, "quarterTurns"));
    check(reportsPanel({.rect = left, .take = "a", .opacity = 1.5f}, "opacity"));
    check(reportsPanel({.rect = left, .take = "a", .opacity = -0.1f}, "opacity"));
    check(reportsPanel({.rect = left, .take = "a", .zoom = 0.9f}, "zoom"));

    // The window has the native frame's full height, so it can only pan sideways.
    check(reportsPanel({.rect = left, .take = "a", .panY = 0.1f}, "warning: "));
    check(!reportsPanel({.rect = left, .take = "a", .panX = 0.1f}, "warning: "));
    check(reportsOnly(Film {{{.number = 1, .start = 0.0, .end = 1.0}}},
                      "no panels"));
};

auto realFilm = test("Timeline/theAvengerIsCompleteAndSound") = []
{
    const auto& film = theAvenger();
    auto panels = std::size_t {0};
    auto numbers = std::set<int> {};
    auto takes = std::set<std::string> {};

    for (const auto& shot: film.shots())
    {
        numbers.insert(shot.number);
        panels += shot.panels.size();

        for (const auto& panel: shot.panels)
            takes.insert(panel.take);
    }

    check(film.validate().empty());
    check(numbers.size() == 132);
    check(film.shots().size() == 139);
    check(panels == 328);
    check(takes.size() == 122);
    check(!takes.contains("unassigned"));
    check(near(film.duration(), 196.76));
};

auto realFrames = test("Timeline/theAvengerFindsTheShotOfEveryFrame") = []
{
    const auto& film = theAvenger();
    auto wrong = 0;

    for (const auto& shot: film.shots())
    {
        auto first = std::lround(shot.start * 25.0);
        auto last = std::lround(shot.end * 25.0) - 1;

        for (auto frame: {first, last})
            if (film.shotAt(static_cast<double>(frame) * 0.04).number != shot.number
                || film.shotAt(static_cast<double>(frame) / 25.0).number
                       != shot.number)
                ++wrong;
    }

    check(wrong == 0);
};

auto realShots = test("Timeline/theAvengerMatchesTheMeasuredShots") = []
{
    const auto& film = theAvenger();

    const auto& first = film.shotAt(0.0);
    check(first.number == 1);
    check(near(first.end, 5.80));
    check(near(first.fadeInDelay, 1.14));
    check(near(first.fadeIn, 2.34));
    check(first.panels.size() == 1);
    check(sameRect(first.panels[0].rect, {0, 0, 1280, 720}));

    const auto& inset = realShot(8);
    check(sameRect(inset.panels[1].rect, {828, 370, 436, 343}));
    check(near(inset.panels[1].opacity, 0.84));

    // The inset comes first in the measurements but is drawn on top.
    const auto& reordered = realShot(43);
    check(reordered.panels[1].rect.w < reordered.panels[0].rect.w);

    const auto& busiest = realShot(53);
    check(busiest.panels.size() == 7);
    check(busiest.panels[2].take == "bassist/standing-sunglasses");
    check(busiest.panels[2].quarterTurns == 1);
    check(busiest.panels[3].take == "vocalist/face-ecu-bleached");
    check(sameRect(busiest.panels[2].rect, {8, 3, 399, 708}));
    check(sameRect(busiest.panels[6].rect, {1115, 376, 153, 333}));

    const auto& last = film.shotAt(film.duration());
    check(last.number == 132);
    check(near(last.start, 172.76));
    check(last.panels.size() == 2);
    check(sameRect(last.panels[1].rect, {640, 366, 598, 337}));
    check(last.panels[0].take == "graphic/end-card");
    check(realShot(131).panels[0].take == "graphic/logo");
};

auto realSplits = test("Timeline/theAvengerSplitsShotsAtHiddenCuts") = []
{
    const auto& film = theAvenger();
    const auto& before = film.shotAt(134.80);
    const auto& after = film.shotAt(134.84);

    check(before.number == 106 && before.part == 1);
    check(after.number == 106 && after.part == 2);
    check(before.panels[1].take == "bassist/plucking-ecu");
    check(after.panels[1].take == "vocalist/canted-narrow-red");
    check(sameRect(after.panels[1].rect, {576, 5, 268, 342}));

    // Only the second panel is cut.
    auto running = film.activePanels(134.80);
    auto cut = film.activePanels(134.84);

    for (auto panel: {0, 1, 2, 3, 4})
        check((running[panel].key == cut[panel].key) == (panel != 1));

    check(sameRect(film.shotAt(147.36).panels[0].rect, {6, 8, 358, 134}));
    check(sameRect(film.shotAt(147.40).panels[0].rect, {52, 2, 256, 144}));

    // Panels that a wipe has taken off.
    check(film.shotAt(53.80).panels.size() == 1);
    check(film.shotAt(107.72).panels.size() == 1);
    check(film.shotAt(149.40).panels.size() == 3);
    check(film.shotAt(149.44).panels.size() == 2);
};

auto realOffsets = test("Timeline/theAvengerKeepsPanelsThatMissTheirCut") = []
{
    const auto& film = theAvenger();

    // One comes a frame before its shot, over the drums, and plays on.
    auto early = film.activePanels(107.80);
    auto shot = film.activePanels(107.84);
    check(film.shotAt(107.76).panels.size() == 1);
    check(early.size() == 2 && shot.size() == 2);
    check(early[1].take == "jordan/profile-high-close");
    check(early[1].key == shot[1].key);

    // One comes a frame after the others of its shot.
    auto without = film.activePanels(153.60);
    auto with = film.activePanels(153.64);
    check(without.size() == 3 && with.size() == 4);
    check(with[1].take == "bassist/on-piano-stool");
    check(without[0].key == with[0].key);
    check(without[1].key == with[2].key);
    check(without[2].key == with[3].key);
};

auto realFraming = test("Timeline/theAvengerFramesItsTakes") = []
{
    check(realShot(3).panels[0].take
          == "jordan/ipad-lap-high-front-roll36cw");
    check(realShot(5).panels[2].take
          == "jordan/ipad-lap-high-front-roll31ccw");
    check(realShot(6).panels[0].take
          == "jordan/ipad-lap-high-front-roll31ccw");
    check(realShot(7).panels[1].take == "jordan/ipad-lap-high-front-level");

    const auto& mirrored = realShot(130).panels[1];
    check(mirrored.take == "vocalist/front-window");
    check(mirrored.mirror);
    check(mirrored.quarterTurns == 0);
    check(mirrored.zoom == 1.18f);

    for (const auto& turned: realShot(46).panels)
        check(turned.quarterTurns == 1 && !turned.mirror);
};
