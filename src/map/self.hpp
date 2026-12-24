// The file of the running program, as its system names it; empty where there is none (a browser).
#pragma once
#include <filesystem>

namespace map {
std::filesystem::path self();
}
