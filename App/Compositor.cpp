#include "App/Compositor.h"

#include "App/PictureCheck.h"
#include "App/Settling.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <utility>

namespace Avenger
{
namespace GPU = eacp::GPU;
using eacp::Graphics::Color;

namespace
{
constexpr auto longestStep = 0.5;

PixelSize sizeOf(const GPU::Frame& frame)
{
    auto size = frame.pixelSize();
    return {static_cast<int>(std::lround(size.x)),
            static_cast<int>(std::lround(size.y))};
}

GPU::Texture makeTarget(const PixelSize& size)
{
    return GPU::Device::shared().makeTexture(
        {.width = size.width,
         .height = size.height,
         .format = GPU::TextureFormat::BGRA8Unorm,
         .renderTarget = true},
        nullptr);
}

std::vector<std::uint8_t> bytesOf(const GPU::Texture& texture)
{
    auto pixelCount = static_cast<std::size_t>(texture.width())
                      * static_cast<std::size_t>(texture.height());
    auto bytes = std::vector<std::uint8_t>(pixelCount * 4);
    texture.read(bytes.data());
    return bytes;
}

// FNV-1a.
std::uint64_t hashOf(const ActivePanel& panel)
{
    auto hash = std::uint64_t {14695981039346656037u};
    auto add = [&hash](std::uint64_t byte)
    { hash = (hash ^ (byte & 0xff)) * 1099511628211u; };

    for (auto letter: panel.take)
        add(static_cast<unsigned char>(letter));

    for (int shift = 0; shift < 64; shift += 8)
        add(panel.key >> shift);

    return hash;
}

// Dark and nearly neutral, a little different for every take and cut. Light when
// AVENGER3D_LIGHT_PANELS is set, to check effects before the takes exist.
Color standInColour(const ActivePanel& panel)
{
    static const auto isLight = std::getenv("AVENGER3D_LIGHT_PANELS") != nullptr;
    auto hash = hashOf(panel);
    auto share = [hash](int shift)
    { return static_cast<float>((hash >> shift) & 0xff) / 255.f; };

    auto grey = isLight ? 0.45f + 0.5f * share(8) : 0.14f + 0.12f * share(8);
    return {grey + 0.05f * share(16),
            grey + 0.05f * share(24),
            grey + 0.05f * share(32),
            panel.opacity};
}
} // namespace

Compositor::Compositor(const Film& filmToDraw, RenderQuality qualityToUse)
    : film(filmToDraw)
    , quality(qualityToUse)
{
}

void Compositor::setAssumedTake(const Take& take)
{
    assumedTake = take;
    screens.clear();
    upcoming.clear();
}

int Compositor::settlingDraws() const
{
    return quality == RenderQuality::Live ? liveSettlingFrames : settlingFrames;
}

const Take* Compositor::takeFor(const ActivePanel& panel) const
{
    if (const auto* take = findTake(panel.take);
        take != nullptr && findStage(take->stage) != nullptr)
        return take;

    return assumedTake ? &*assumedTake : nullptr;
}

PanelTarget Compositor::targetFor(const ActivePanel& panel,
                                  const PixelRect& canvas) const
{
    return panelTarget(panel, panelRect(panel, canvas));
}

void Compositor::reserve(std::vector<ActivePanel> panelsToReserve)
{
    toReserve = std::move(panelsToReserve);
}

bool Compositor::makeReserve(GPU::Frame& frame)
{
    auto picture = sizeOf(frame);

    if (toReserve.empty() || picture.width < 1 || picture.height < 1)
        return !toReserve.empty();

    auto panel = std::move(toReserve.back());
    toReserve.pop_back();

    if (const auto* take = takeFor(panel))
    {
        auto renderer = std::make_unique<TakeRenderer>(quality);
        auto size = targetFor(panel, canvasIn(picture)).size;

        if (renderer->setTake(*take))
        {
            auto target = makeTarget(size);
            auto redirect = GPU::Frame::Redirect {frame, target, 1.f};
            renderer->warmUp(frame, 0.0, panel.crop);
            spares.push_back({.size = size, .renderer = std::move(renderer)});
        }
    }

    return !toReserve.empty();
}

// Of the same stage, or its shaders and lighting would have to be made anew.
std::unique_ptr<TakeRenderer> Compositor::rendererFor(const Take& take,
                                                      const PixelSize& size)
{
    auto best = spares.end();

    for (auto spare = spares.begin(); spare != spares.end(); ++spare)
        if (spare->renderer->getStageId() == take.stage
            && (best == spares.end() || spare->size == size))
            best = spare;

    if (best == spares.end())
        return std::make_unique<TakeRenderer>(quality);

    auto renderer = std::move(best->renderer);
    spares.erase(best);
    return renderer;
}

void Compositor::retire(Screen& screen)
{
    if (quality == RenderQuality::Live && screen.hasTake)
        spares.push_back(
            {.size = screen.target.size, .renderer = std::move(screen.renderer)});
}

template <typename IsOver>
void Compositor::retireFrom(Screens& from, IsOver isOver)
{
    std::erase_if(from,
                  [this, &isOver](const auto& entry)
                  {
                      if (!isOver(entry.first, *entry.second))
                          return false;

                      retire(*entry.second);
                      return true;
                  });
}

std::unique_ptr<Compositor::Screen>
    Compositor::makeScreen(const ActivePanel& panel, const PixelRect& canvas)
{
    auto screen = std::make_unique<Screen>();
    screen->crop = panel.crop;

    if (const auto* graphic = findGraphic(panel.take))
    {
        screen->page.emplace(*graphic);
        return screen;
    }

    if (const auto* take = takeFor(panel))
    {
        // Before the first frame there is no canvas yet.
        auto size = canvas.width > 0 ? targetFor(panel, canvas).size : PixelSize {};
        screen->renderer = rendererFor(*take, size);
        screen->hasTake = screen->renderer->setTake(*take);
    }

    return screen;
}

std::unique_ptr<Compositor::Screen> Compositor::takeUpcoming(ContinuityKey key)
{
    auto found = upcoming.find(key);

    if (found == upcoming.end()
        || std::abs(found->second->neededAt - *time) > longestStep)
        return {};

    auto screen = std::move(found->second);
    upcoming.erase(found);
    return screen;
}

bool Compositor::moveTo(double filmTime)
{
    auto jumped = time && (filmTime < *time || filmTime > *time + longestStep);

    if (jumped)
        for (auto& [key, screen]: screens)
        {
            if (screen->renderer)
                screen->renderer->cut();

            screen->rendered = false;
        }

    time = filmTime;
    panels = film.activePanels(filmTime);

    retireFrom(screens,
               [this](ContinuityKey key, const Screen&)
               {
                   return std::ranges::none_of(panels,
                                               [key](const ActivePanel& panel)
                                               { return panel.key == key; });
               });

    auto needsSettling = false;

    for (const auto& panel: panels)
    {
        auto& screen = screens[panel.key];

        if (screen == nullptr)
            screen = takeUpcoming(panel.key);

        if (screen == nullptr)
            screen = makeScreen(panel, lastCanvas);

        needsSettling = needsSettling || screen->needsSettling();
    }

    retireFrom(upcoming,
               [jumped, filmTime](ContinuityKey, const Screen& screen)
               { return jumped || filmTime >= screen.neededAt; });

    return needsSettling;
}

void Compositor::drawAhead(GPU::Frame& frame, const ActivePanel& panel)
{
    auto& screen = *upcoming.at(panel.key);
    draw(frame, panel, screen, screen.neededAt);
    ++screen.preparingDraws;

    // The first frame on screen is the last of them.
    screen.rendered = screen.preparingDraws >= settlingDraws() - 1;
}

bool Compositor::prepare(GPU::Frame& frame, double timeAhead, int mostDraws)
{
    auto picture = sizeOf(frame);

    if (picture.width < 1 || picture.height < 1)
        return true;

    lastCanvas = canvasIn(picture);
    auto coming = film.activePanels(timeAhead);
    std::erase_if(coming,
                  [this](const ActivePanel& panel)
                  { return screens.contains(panel.key); });

    auto unsettled = std::vector<const ActivePanel*> {};
    auto drawsOf = [this](const ActivePanel* panel)
    { return upcoming.at(panel->key)->preparingDraws; };

    for (const auto& panel: coming)
    {
        auto& screen = upcoming[panel.key];

        if (screen == nullptr)
        {
            screen = makeScreen(panel, lastCanvas);
            screen->neededAt = timeAhead;

            if (screen->page)
                paint(frame, panel, *screen, timeAhead);

            return true;
        }

        if (screen->needsSettling())
            unsettled.push_back(&panel);
    }

    std::ranges::stable_sort(unsettled, {}, drawsOf);

    // A renderer's first draw makes its targets, and is slow.
    auto isFirstDraw = !unsettled.empty() && drawsOf(unsettled.front()) == 0;
    auto count = std::min(unsettled.size(),
                          static_cast<std::size_t>(
                              isFirstDraw ? 1 : std::max(1, mostDraws)));

    for (std::size_t index = 0; index < count; ++index)
        drawAhead(frame, *unsettled[index]);

    return std::ranges::any_of(
        unsettled,
        [this](const ActivePanel* panel)
        { return upcoming.at(panel->key)->needsSettling(); });
}

// A new texture every time: frames on their way to the screen may still read the
// one before.
void Compositor::paint(GPU::Frame& frame,
                       const ActivePanel& panel,
                       Screen& screen,
                       double takeTime)
{
    screen.target =
        graphicTarget(panel, panelRect(panel, canvasIn(sizeOf(frame))));
    auto size = screen.target.size;

    if (!screen.page->update(takeTime, size.width, size.height))
        return;

    auto pixels = screen.page->getCanvas().toBytes();
    screen.texture.emplace(GPU::Device::shared().makeTexture(
        {.width = size.width, .height = size.height}, pixels.data()));
}

void Compositor::draw(GPU::Frame& frame,
                      const ActivePanel& panel,
                      Screen& screen,
                      double takeTime)
{
    auto canvas = canvasIn(sizeOf(frame));

    if (!screen.texture || screen.canvas != canvas)
    {
        screen.canvas = canvas;
        screen.target = targetFor(panel, canvas);
        screen.texture.emplace(makeTarget(screen.target.size));
    }

    auto redirect = GPU::Frame::Redirect {frame, *screen.texture, 1.f};
    screen.renderer->render(frame, takeTime, screen.crop);
}

void Compositor::settle(GPU::Frame& frame, double takeTime)
{
    for (const auto& panel: panels)
        if (auto& screen = *screens.at(panel.key); screen.needsSettling())
            draw(frame, panel, screen, takeTime);
}

void Compositor::render(GPU::Frame& frame)
{
    auto picture = sizeOf(frame);

    if (picture.width < 1 || picture.height < 1)
        return;

    lastCanvas = canvasIn(picture);

    for (const auto& panel: panels)
        if (auto& screen = *screens.at(panel.key); screen.hasTake)
        {
            draw(frame, panel, screen, *time);
            screen.rendered = true;
        }
        else if (screen.page)
        {
            paint(frame, panel, screen, *time);
        }

    auto pass = frame.beginPass({.clearColor = Color::black()});

    for (const auto& panel: panels)
    {
        const auto& screen = *screens.at(panel.key);
        auto canvas = canvasIn(picture);
        auto quad = panelQuad(
            panelRect(panel, canvas), panel.quarterTurns, panel.mirror);

        if (!panel.effects.isPlain())
        {
            auto layout = PanelEffectLayout {
                .effects = panel.effects, .canvas = canvas, .panel = panel.rect};

            if (screen.texture)
                painter.drawImage(pass,
                                  picture,
                                  *screen.texture,
                                  screen.target.window,
                                  quad,
                                  panel.opacity,
                                  layout);
            else
                painter.drawFlat(
                    pass, picture, quad, standInColour(panel), layout);
        }
        else if (screen.texture)
            painter.drawImage(pass,
                              picture,
                              *screen.texture,
                              screen.target.window,
                              quad,
                              panel.opacity);
        else
            painter.drawFlat(pass, picture, quad, standInColour(panel));
    }
}

std::string Compositor::findUndrawnPanel(bool readAll)
{
    for (const auto& panel: panels)
    {
        auto& screen = *screens.at(panel.key);

        if (screen.texture && !screen.texture->isValid())
            return panel.take;

        if (!screen.hasTake || !screen.texture || (screen.wasSeen && !readAll))
            continue;

        if (isFlat(bytesOf(*screen.texture)))
            return panel.take;

        screen.wasSeen = true;
    }

    return {};
}
} // namespace Avenger
