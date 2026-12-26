#include "PCH.h"

#include "fixes/light_added_twice.h"

#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

namespace
{
    struct SceneLight
    {
        std::shared_ptr<RE::NiLight> light;
    };

    using Lights = std::vector<std::shared_ptr<SceneLight>>;

    // only the address counts, so the light is no real one
    std::shared_ptr<SceneLight> Entry(std::uintptr_t a_address)
    {
        return std::make_shared<SceneLight>(std::shared_ptr<RE::NiLight>(reinterpret_cast<RE::NiLight*>(a_address), [](auto*) {}));
    }

    void Check(const Lights& a_added, const Lights& a_removed, std::uintptr_t a_light, const SceneLight* a_wanted, const std::string& a_name)
    {
        if (Fixes::LightAddedTwice::detail::FindQueued(a_added, a_removed, reinterpret_cast<const RE::NiLight*>(a_light)) != a_wanted)
            throw std::runtime_error(a_name);
    }
}

int main()
{
    try {
        const auto one = Entry(0x1000);
        const auto two = Entry(0x2000);
        const auto oneAgain = Entry(0x1000);

        Check({}, {}, 0x1000, nullptr, "an empty queue holds no light");
        Check({ one, two }, {}, 0x1000, one.get(), "the first queued light is found");
        Check({ one, two }, {}, 0x2000, two.get(), "the last queued light is found");
        Check({ nullptr, two }, {}, 0x2000, two.get(), "an empty place is passed over");
        Check({ one, two }, {}, 0x3000, nullptr, "another light is not queued");
        Check({ one }, { one }, 0x1000, nullptr, "a light on its way out does not count");
        Check({ one, oneAgain }, { one }, 0x1000, oneAgain.get(), "its newer entry counts");
        Check({ one }, { two }, 0x1000, one.get(), "another light's removal changes nothing");
    } catch (const std::exception& error) {
        std::cerr << "wrong: " << error.what() << '\n';
        return 1;
    }
    return 0;
}
