#include "App/PlayerView.h"

#include "App/Settling.h"
#include "Film/Audio/SongMap.h"
#include "Film/Timeline/FilmBuilder.h"

#include <algorithm>
#include <cmath>
#include <set>
#include <string>
#include <utility>

namespace Avenger
{
using eacp::Graphics::KeyEvent;
namespace KeyCode = eacp::Graphics::KeyCode;

namespace
{
constexpr auto framesPerSecond = 60;

// The film is drawn no finer than this, and enlarged to a bigger window.
constexpr auto mostCanvasPixels = 1920.f;

// So that the loading line is on screen before the first step blocks.
constexpr auto framesBeforeLoading = 3;

// The film starts after this many even if its first cut is still not ready.
constexpr auto mostFirstPictureDraws = 900;

constexpr auto seekSeconds = 5.0;

void paintLoading(double, Canvas& canvas)
{
    canvas.drawText("Loading",
                    canvas.getBounds().centre(),
                    22.f,
                    hex(0x8a8a8a),
                    {.align = TextAlign::Centre, .anchor = TextAnchor::Middle});
}

// The graphic is registered on first use, so that it is not listed as one of the
// film's.
const Film& loadingFilm()
{
    static const auto film = []
    {
        GraphicRegistration {
            Graphic {.id = "player/loading",
                     .paint = paintLoading,
                     .stamp = [](double) { return std::int64_t {0}; }}};
        auto builder = FilmBuilder {};
        builder.shot(1, 0.0, 1.0)
            .panel({0, 0, canvasWidth, canvasHeight}, "player/loading");
        return builder.build();
    }();

    return film;
}

std::set<std::string> stagesOf(const Film& film,
                               const std::optional<Take>& assumedTake)
{
    auto stages = std::set<std::string> {};

    for (const auto& shot: film.shots())
        for (const auto& panel: shot.panels)
            if (const auto* take = findTake(panel.take))
                stages.insert(take->stage);

    if (assumedTake)
        stages.insert(assumedTake->stage);

    return stages;
}
} // namespace

PlayerView::PlayerView(const Film& filmToShow,
                       const std::optional<Take>& assumedTake,
                       const PlaybackRequest& requestToUse)
    : film(filmToShow)
    , request(requestToUse)
    , compositor(filmToShow, RenderQuality::Live)
    , loadingPicture(loadingFilm())
{
    // The panels' renderers antialias in their own targets.
    setSampleCount(1);
    setContinuous(true);
    setMaxFps(framesPerSecond);

    if (assumedTake)
        compositor.setAssumedTake(*assumedTake);

    loadingPicture.moveTo(0.0);
    planLoading(assumedTake);
    focus();
}

void PlayerView::planLoading(const std::optional<Take>& assumedTake)
{
    loadingSteps.push_back(
        [this]
        { music.emplace(film.duration(), request.output, request.syncOffset); });

    // Performances ask for it in every frame.
    loadingSteps.push_back([] { theSong(); });

    for (const auto& stage: stagesOf(film, assumedTake))
        loadingSteps.push_back([stage] { findStage(stage); });

    // Cheap to ask for here, and made one a frame once the stages are there.
    auto stageOf = [assumedTake](const ActivePanel& panel)
    {
        if (const auto* take = findTake(panel.take))
            return take->stage;

        auto isGraphic = findGraphic(panel.take) != nullptr;
        return assumedTake && !isGraphic ? assumedTake->stage : std::string {};
    };
    compositor.reserve(mostPanelsAtOnce(film, stageOf));

    loadingSteps.push_back([this] { player.emplace(film, *music, request.player); });
}

void PlayerView::update(eacp::Threads::FrameTime)
{
    followWindow();

    if (loading && loadingFrames < framesBeforeLoading)
        return;

    if (!loadingSteps.empty())
    {
        loadingSteps.front()();
        loadingSteps.pop_front();
        reserving = loadingSteps.empty();
        return;
    }

    if (reserving)
        return;

    current = player->nextFrame();
    compositor.moveTo(current->time);
}

void PlayerView::render(eacp::GPU::Frame& frame)
{
    if (loading)
    {
        renderLoading(frame);
        return;
    }

    prepareAhead(frame);
    compositor.render(frame);
}

void PlayerView::renderLoading(eacp::GPU::Frame& frame)
{
    ++loadingFrames;

    if (reserving)
        reserving = compositor.makeReserve(frame);

    if (current)
    {
        compositor.settle(frame, current->time);
        prepareAhead(frame);
        ++firstPictureDraws;

        if ((firstPictureDraws >= liveSettlingFrames && player->isReadyForCuts())
            || firstPictureDraws >= mostFirstPictureDraws)
        {
            loading = false;
            player->play();
        }
    }

    loadingPicture.render(frame);
}

void PlayerView::prepareAhead(eacp::GPU::Frame& frame)
{
    // A frame may be drawn again without an update, as while resizing.
    auto calls = std::exchange(current->prepareCalls, 0);

    if (calls == 0)
        return;

    auto workRemains = true;

    for (int call = 0; call < calls && workRemains; ++call)
        workRemains =
            compositor.prepare(frame, *current->cutAhead, current->mostDraws);

    player->setWorkRemains(workRemains);
}

void PlayerView::followWindow()
{
    auto* window = getWindow();

    if (window == nullptr)
        return;

    if (std::exchange(request.fullScreen, false))
        window->setFullScreen(true);

    auto bounds = getLocalBounds();
    auto canvasPoints = std::min(bounds.w, bounds.h * nativeAspect);
    auto pixelsPerPoint = backingScale() / renderScale();

    if (canvasPoints > 0.f && pixelsPerPoint > 0.f)
        setRenderScale(
            std::min(1.f, mostCanvasPixels / (canvasPoints * pixelsPerPoint)));
}

void PlayerView::toggleFullScreen()
{
    if (auto* window = getWindow())
        window->setFullScreen(!window->isFullScreen());
}

void PlayerView::keyDown(const KeyEvent& event)
{
    if (event.modifiers.command || event.modifiers.control || !handleKey(event))
        passKeyOn();
}

bool PlayerView::handleKey(const KeyEvent& event)
{
    if (event.keyCode == KeyCode::Escape || event.keyCode == KeyCode::Q)
    {
        eacp::Apps::quit();
        return true;
    }

    // A key held down seeks on, and switches only once.
    if (event.keyCode == KeyCode::F)
    {
        if (!event.isRepeat)
            toggleFullScreen();

        return true;
    }

    auto isSwitch = event.keyCode == KeyCode::Space || event.keyCode == KeyCode::R;

    if (loading || (event.isRepeat && isSwitch))
        return true;

    switch (event.keyCode)
    {
        case KeyCode::Space:
            player->togglePause();
            return true;
        case KeyCode::LeftArrow:
            player->seekBy(-seekSeconds);
            return true;
        case KeyCode::RightArrow:
            player->seekBy(seekSeconds);
            return true;
        case KeyCode::UpArrow:
            player->nextCut();
            return true;
        case KeyCode::DownArrow:
            player->previousCut();
            return true;
        case KeyCode::R:
            player->restart();
            return true;
        default:
            return false;
    }
}
} // namespace Avenger
