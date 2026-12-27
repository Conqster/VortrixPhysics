// Part of Vortrix Physics Engine
// SPDX-FileCopyrightText: 2026 Jagunmolu (Conqster)
// SPDX-License-Identifier: MIT

/// force device (or devices) to use main graphics card 
/// not intergrated 
#ifdef _WIN32
extern "C" {
	//__declspec(dllexport) unsigned long NvOptimusEnablement = 0x00000001;
	//__declspec(dllexport) int AmdPowerXpressRequestHighPerformance = 1;
}
#endif //__WIN32