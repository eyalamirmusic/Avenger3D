#include "App/Output.h"

#include "App/PictureCheck.h"

#include <eacp/Core/Utils/Console.h>
#include <eacp/Core/Utils/Files.h>
#include <eacp/Core/Utils/Format.h>

#include <cstdlib>
#include <exception>
#include <stdexcept>

namespace Avenger
{
namespace
{
// As a lost device leaves the picture.
bool failsOnPurpose()
{
    static auto left = []
    {
        const auto* count = std::getenv("AVENGER3D_FAIL_PICTURES");
        return count != nullptr ? std::atoi(count) : 0;
    }();

    return left > 0 && left-- > 0;
}
} // namespace

void savePicture(const eacp::Graphics::Image& picture, const eacp::FilePath& path)
{
    // An old picture must not be there to be taken for the new one.
    eacp::Files::removeFile(path);

    if (!picture.isValid())
        throw std::runtime_error("the frame did not read back");

    picture.save(path);

    if (!eacp::Files::isFile(path))
        throw std::runtime_error(
            eacp::Strings::format("could not write {}", path.str()));
}

bool wasDeviceLost()
{
    static const auto first = eacp::GPU::Device::shared().backendGeneration();
    return eacp::GPU::Device::shared().backendGeneration() != first;
}

void requireGpu()
{
    if (wasDeviceLost())
        throw RenderFailure("the graphics device was lost; start a new run");

    if (!eacp::GPU::Device::shared().isValid())
        throw std::runtime_error("no GPU device");
}

eacp::Graphics::Image renderPicture(eacp::GPU::GPUView& view)
{
    auto picture = view.renderToImage(1.f);

    if (failsOnPurpose())
        picture = {picture.width(), picture.height()};

    if (wasDeviceLost())
        throw RenderFailure("the graphics device was lost; start a new run");

    requireDrawn(picture);
    return picture;
}

int exitCodeOf(const std::function<void()>& command)
{
    try
    {
        command();
        return 0;
    }
    catch (const std::exception& error)
    {
        eacp::Console::printError(
            eacp::Strings::format("Avenger3D: {}", error.what()));
        return 1;
    }
}
} // namespace Avenger
