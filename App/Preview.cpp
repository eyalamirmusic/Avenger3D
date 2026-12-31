#include "App/Preview.h"

#include "Film/Core/Stage.h"

#include <eacp/Core/Utils/Format.h>
#include <eacp/Core/Utils/Strings.h>

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace Avenger
{
using namespace EACPModels;
namespace Strings = eacp::Strings;

namespace
{
Vector<float> parseNumbers(const std::string& option,
                           const std::string& text,
                           int count)
{
    auto numbers = Vector<float> {};

    for (const auto& part: Strings::split(text, ','))
        if (auto number = Strings::tryParse<float>(part))
            numbers.add(*number);
        else
            throw std::invalid_argument(
                Strings::format("{} has '{}', not a number", option, part));

    if (numbers.size() != count)
        throw std::invalid_argument(
            Strings::format("{} needs {} numbers with commas", option, count));

    return numbers;
}

Vec3 parsePoint(const std::string& option, const std::string& text)
{
    auto numbers = parseNumbers(option, text, 3);
    return {numbers[0], numbers[1], numbers[2]};
}

CropWindow parseCrop(const std::string& text)
{
    auto numbers = parseNumbers("--crop", text, 4);

    if (numbers[2] <= 0.f || numbers[3] <= 0.f)
        throw std::invalid_argument("--crop needs a width and height above 0");

    return {.centreX = numbers[0],
            .centreY = numbers[1],
            .width = numbers[2],
            .height = numbers[3]};
}

// From the front, where performers face, a little to one side and above the
// middle; inside the bounds, so that no wall of a closed room is in the way.
CameraPose defaultView(const Bounds& bounds)
{
    auto half = bounds.size() * 0.5f;

    auto view = CameraPose {};
    view.target = bounds.centre();
    view.eye =
        view.target + Vec3 {half.x * 0.35f, half.y * 0.35f, half.z * 0.92f};
    view.farPlane = 200.f;
    return view;
}

Take freeCamera(const PreviewRequest& request)
{
    const auto* stage = findStage(request.stage);

    if (stage == nullptr)
        throw std::invalid_argument(
            Strings::format("there is no stage '{}', see --list", request.stage));

    auto view = defaultView(stage->getModel().bounds);
    view.fieldOfView = request.fieldOfView;

    if (!request.eye.empty())
        view.eye = parsePoint("--eye", request.eye);

    if (!request.target.empty())
        view.target = parsePoint("--target", request.target);

    if (length(view.target - view.eye) < 1e-4f)
        throw std::invalid_argument("--eye and --target are the same point");

    auto take = Take {};
    take.id = "preview";
    take.stage = request.stage;
    take.camera = [view](double) { return view; };
    return take;
}

} // namespace

Take registeredTake(const std::string& id)
{
    const auto* take = findTake(id);

    if (take == nullptr)
        throw std::invalid_argument(
            Strings::format("there is no take '{}', see --list", id));

    if (findStage(take->stage) == nullptr)
        throw std::invalid_argument(Strings::format(
            "take '{}' is on stage '{}', which does not exist", id, take->stage));

    return *take;
}

namespace
{
int rounded(float pixels)
{
    return std::max(1, static_cast<int>(std::lround(pixels)));
}

void chooseSize(Preview& preview, const PreviewRequest& request)
{
    constexpr auto croppedLongSide = 1080.f;
    constexpr auto nativeWidth = 1920;

    auto aspect = preview.crop ? aspectOf(*preview.crop) : nativeAspect;
    preview.width = request.width;
    preview.height = request.height;

    if (request.width == 0 && request.height == 0)
        preview.width = preview.crop
                            ? rounded(croppedLongSide * std::min(1.f, aspect))
                            : nativeWidth;

    if (preview.width == 0)
        preview.width = rounded(static_cast<float>(preview.height) * aspect);

    if (preview.height == 0)
        preview.height = rounded(static_cast<float>(preview.width) / aspect);
}
} // namespace

bool PreviewRequest::isEmpty() const
{
    return take.empty() && stage.empty() && eye.empty() && target.empty()
           && crop.empty() && !reaim;
}

Preview choosePreview(const PreviewRequest& request)
{
    auto isFree = !request.stage.empty();

    if (isFree && !request.take.empty())
        throw std::invalid_argument("--take and --stage do not go together");

    if (!isFree && !(request.eye.empty() && request.target.empty()))
        throw std::invalid_argument("--eye and --target need --stage");

    if (!request.crop.empty() && request.width > 0 && request.height > 0)
        throw std::invalid_argument("--crop sets the shape: give only one of "
                                    "--width and --height, or neither");

    auto id = request.take.empty() ? std::string {defaultTake} : request.take;

    auto preview = Preview {};
    preview.graphic = isFree ? nullptr : findGraphic(id);

    if (preview.graphic == nullptr)
        preview.take = isFree ? freeCamera(request) : registeredTake(id);

    if (!request.crop.empty())
        preview.crop = parseCrop(request.crop);

    if (request.reaim)
        preview.method = CropMethod::Reaimed;

    chooseSize(preview, request);
    return preview;
}

std::string describeRegistry()
{
    auto text = std::string {"Stages:"};

    for (const auto& id: stageIds())
        text += Strings::format("\n  {}", id);

    text += "\nTakes:";

    for (const auto& id: takeIds())
        text += Strings::format("\n  {}  (stage {})", id, findTake(id)->stage);

    text += "\nGraphics:";

    for (const auto& id: graphicIds())
        text += Strings::format("\n  {}", id);

    return text;
}
} // namespace Avenger
