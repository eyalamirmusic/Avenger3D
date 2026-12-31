#pragma once

#include <eacp/Core/Utils/FilePath.h>
#include <eacp/GPU/GPU.h>
#include <eacp/Graphics/Graphics.h>

#include <functional>

namespace Avenger
{
// Writes a PNG. Throws std::runtime_error when the picture is not valid or did
// not reach the disk; an older file of that name is gone in either case.
void savePicture(const eacp::Graphics::Image& picture, const eacp::FilePath& path);

// True once the graphics device has been replaced after a loss. What was on the
// old one, such as the stages, is gone, so this run can draw nothing whole.
bool wasDeviceLost();

// Throws std::runtime_error without a GPU, RenderFailure once it was lost.
void requireGpu();

// The view's next frame, off-screen. Throws RenderFailure when the graphics card
// did not draw it. AVENGER3D_FAIL_PICTURES=<n> makes the first n fail, to test
// what follows.
eacp::Graphics::Image renderPicture(eacp::GPU::GPUView& view);

// Runs a command of the app: 0, or 1 after printing what it threw.
int exitCodeOf(const std::function<void()>& command);
} // namespace Avenger
