#include "app/game.hpp"

namespace app {
namespace {
class Sound : public Layer {};
}
std::unique_ptr<Layer> makeSound() { return std::make_unique<Sound>(); }
}  // namespace app
