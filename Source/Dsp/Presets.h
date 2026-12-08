#pragma once

#include "Params.h"

namespace mb
{

struct Preset
{
    const char* name;
    const char* category;
    Params params;
};

int presetCount();
const Preset& preset (int index);

} // namespace mb
