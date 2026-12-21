// Factory sound library.
#pragma once

#include "Synth.h"

namespace chd
{
const std::vector<Sound>& factorySounds();   // treble sounds: core bank followed by the night bank
const std::vector<Sound>& bassSounds();
int  numCoreSounds();                        // index of the first night-bank sound
int  numCoreBassSounds();
const char* soundCategory (int index);
} // namespace chd
