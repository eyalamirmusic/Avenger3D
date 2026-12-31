#pragma once

#include "App/Still.h"

#include <eacp/Core/Utils/FilePath.h>

namespace Avenger
{
// Draws many stills in one run. The list is a text file with a still a line: its
// PNG, then the options a run of its own would take. Blank lines and lines that
// start with # do not count; "double quotes" hold a name with spaces together.
//
// `defaults` is what a line has where it says nothing. A line that fails prints
// why and the rest go on; the exit code is then 1.
int saveStills(const eacp::FilePath& list, const StillRequest& defaults);
} // namespace Avenger
