#pragma once

#include "Film/Core/Crop.h"
#include "Film/Graphics/Graphic.h"

#include <optional>
#include <string>

namespace Avenger
{
inline constexpr auto defaultTake = "placeholder/wide";

// What the command line asks to look at: a take, or a stage through a free
// camera. With neither, the default take.
struct PreviewRequest
{
    // True when it asks for none of that, but perhaps a size.
    bool isEmpty() const;

    std::string take;
    std::string stage;

    // The free camera, "x,y,z" in metres; empty for the stage's default view.
    std::string eye;
    std::string target;
    float fieldOfView = 50.f;

    // A window of the native frame, "cx,cy,w,h"; empty for no crop.
    std::string crop;
    bool reaim = false;

    // In pixels; 0 follows from the other side, or from the defaults.
    int width = 0;
    int height = 0;
};

struct Preview
{
    // Null for a take.
    const Graphic* graphic = nullptr;
    Take take;
    std::optional<CropWindow> crop;
    CropMethod method = CropMethod::Exact;
    int width = 0;
    int height = 0;
};

// Throws std::invalid_argument when there is no such take, or no stage for it.
Take registeredTake(const std::string& id);

// Throws std::invalid_argument, saying what is wrong, for a request that cannot
// be shown.
Preview choosePreview(const PreviewRequest& request);

// Every stage id, every take id with its stage, then every graphic id, a line
// each.
std::string describeRegistry();
} // namespace Avenger
