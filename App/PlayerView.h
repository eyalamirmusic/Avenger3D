#pragma once

#include "App/Compositor.h"
#include "App/Player.h"
#include "App/PlayerMusic.h"

#include <eacp/GPU/GPU.h>
#include <eacp/Graphics/Graphics.h>

#include <deque>
#include <functional>
#include <optional>

namespace Avenger
{
struct PlaybackRequest
{
    PlayerOptions player;
    AudioOutput output = AudioOutput::Speakers;

    // In milliseconds; above 0 the picture runs ahead of the music.
    double syncOffset = 0.0;
    bool fullScreen = false;
};

// The film playing in time with its music. It gets everything ready first,
// behind a line that says so.
class PlayerView : public eacp::GPU::GPUView
{
public:
    // The film has to outlive the view.
    PlayerView(const Film& filmToShow,
               const std::optional<Take>& assumedTake,
               const PlaybackRequest& requestToUse);

    void update(eacp::Threads::FrameTime frameTime) override;
    void render(eacp::GPU::Frame& frame) override;
    void keyDown(const eacp::Graphics::KeyEvent& event) override;

    bool isLoading() const { return loading; }

    // While loading there may be nothing to ask yet.
    void seekTo(double filmTime) { player->seekTo(filmTime); }
    bool hasEnded() const { return player->hasEnded(); }
    double audioPosition() { return music->position(); }
    const PlayerFrame& getCurrentFrame() const { return *current; }

private:
    void planLoading(const std::optional<Take>& assumedTake);
    void renderLoading(eacp::GPU::Frame& frame);
    void prepareAhead(eacp::GPU::Frame& frame);
    void followWindow();
    void toggleFullScreen();
    bool handleKey(const eacp::Graphics::KeyEvent& event);

    const Film& film;
    PlaybackRequest request;
    Compositor compositor;
    Compositor loadingPicture;

    // One is done between two frames.
    std::deque<std::function<void()>> loadingSteps;
    bool loading = true;

    // The compositor's spare renderers are being made, after those steps.
    bool reserving = false;
    int loadingFrames = 0;
    int firstPictureDraws = 0;

    std::optional<PlayerMusic> music;
    std::optional<Player> player;
    std::optional<PlayerFrame> current;
};
} // namespace Avenger
