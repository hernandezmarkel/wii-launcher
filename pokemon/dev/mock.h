#pragma once

#include "wl/pokemon/model.h"

namespace wl::pokemon::dev {

enum class Scenario { Success, WrongEdition, BuildError };
class Mock final : public PortAdapter {
public:
    Capabilities capabilities(const Edition& edition) const override;
    bool submit(const PortRequest& request) override;
    bool cancel(std::string_view edition, std::uint64_t operation) override;
    std::vector<PortEvent> drain() override;
    void advance();

    Scenario scenario = Scenario::Success;

private:
    struct Work {
        PortRequest request;
        Scenario scenario;
        int step = 0;
        bool cancelled = false;
    };
    std::vector<Work> work_;
    std::vector<PortEvent> events_;
};
const std::vector<Species>& species();
ProfileSnapshot profile(bool rival);
ProfileSnapshot battle_profile(bool rival);
std::vector<SaveSlot> saves();

}  // namespace wl::pokemon::dev
