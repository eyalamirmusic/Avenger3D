#pragma once

#include "Film/Core/Take.h"
#include "Film/Timeline/CropWindow.h"

#include <EACPModels/Scene/SceneCamera.h>

namespace Avenger
{
// Width over height of a window of the native frame, as it is seen.
float aspectOf(const CropWindow& crop);

// The largest window of that shape in the middle of the native frame: all its
// height for shapes narrower than 16:9, all its width for wider ones.
CropWindow centredCrop(float aspect);

enum class CropMethod
{
    // The same picture as the native frame, cropped. The renderer has no
    // off-centre lens, so a window away from the middle takes a larger target,
    // of which the panel shows a part: see cropTargetFor().
    Exact,

    // Turns the camera towards the window's middle. The target is the panel
    // alone, but the perspective is that of a turned camera: lines converge
    // differently, the more so the further out the window is. Exact for a
    // window in the middle.
    Reaimed
};

// What to draw into, and which part of it to show, for a panel that shows a
// crop. It depends on the crop alone, so a panel's target keeps its size.
struct CropTarget
{
    // The target's size as a multiple of the panel's, along each side.
    EACPModels::Vec2 scale {1.f, 1.f};

    // The part of the target that is the crop.
    CropWindow window;
};

CropTarget cropTargetFor(const CropWindow& crop,
                         CropMethod method = CropMethod::Exact);

// The camera to draw that target with, at the target's own aspect.
EACPModels::SceneCamera cameraForCrop(const CameraPose& native,
                                      const CropWindow& crop,
                                      CropMethod method = CropMethod::Exact);
} // namespace Avenger
