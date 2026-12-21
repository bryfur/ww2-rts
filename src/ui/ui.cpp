#include "app/game.hpp"

namespace app {
namespace {
class Ui : public Layer {};
}
std::unique_ptr<Layer> makeUi() { return std::make_unique<Ui>(); }
}  // namespace app
