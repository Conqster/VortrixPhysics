// Part of Vortrix Physics Engine
// SPDX-FileCopyrightText: 2026 Jagunmolu (Conqster)
// SPDX-License-Identifier: MIT

#pragma once

#include "Vortrix/Vortrix.h"

//enforce std::min and max over windows
#ifdef _WIN32
    #include <windows.h>
#endif // _WIN32
#undef min
#undef max


using namespace vx;