#pragma once

// Use std::filesystem (C++17+). On macOS this avoids a dirent-based fallback.
#define USE_STD_FILESYSTEM
