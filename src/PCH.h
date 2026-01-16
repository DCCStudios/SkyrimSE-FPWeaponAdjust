#pragma once

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX

#include "RE/Skyrim.h"
#include "SKSE/SKSE.h"

#include <spdlog/sinks/basic_file_sink.h>
#include <SimpleIni.h>
#include <nlohmann/json.hpp>

#include <atomic>
#include <cmath>
#include <mutex>
#include <shared_mutex>
#include <filesystem>
#include <chrono>
#include <fstream>
#include <unordered_map>
#include <unordered_set>
#include <set>
#include <deque>
#include <optional>

#define DLLEXPORT __declspec(dllexport)

// Macro for version-specific offsets (SE, AE, VR)
#define RELOCATION_OFFSET(SE, AE) REL::VariantOffset(SE, AE, 0).offset()

using namespace std::literals;
using json = nlohmann::json;

namespace logger = SKSE::log;
namespace stl = SKSE::stl;

