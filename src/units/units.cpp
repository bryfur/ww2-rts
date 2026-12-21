#include "app/game.hpp"

namespace app {
namespace {
class Units : public Layer {};
}
std::unique_ptr<Layer> makeUnits() { return std::make_unique<Units>(); }
}  // namespace app
