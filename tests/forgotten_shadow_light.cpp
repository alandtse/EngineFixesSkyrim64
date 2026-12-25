#include "PCH.h"

#include "fixes/forgotten_shadow_light.h"

#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

namespace
{
    struct Light
    {
        std::uint32_t holds;

        [[nodiscard]] std::uint32_t GetRefCount() const { return holds; }
    };

    struct SceneLight
    {
        std::shared_ptr<Light> light;
    };

    using Lights = std::vector<std::shared_ptr<SceneLight>>;

    enum class Removal
    {
        kQueues,
        kTakesAtOnce,
        kTakesAll
    };

    // a_holds: how many hold each light; 0 = a scene light without a light, -1 = an empty place
    void Check(const std::vector<int>& a_holds, const std::vector<std::size_t>& a_wanted, Removal a_removal, const std::string& a_name)
    {
        Lights              lights;
        std::vector<Light*> all;
        for (const auto holds : a_holds) {
            auto light = holds > 0 ? std::make_shared<Light>(static_cast<std::uint32_t>(holds)) : nullptr;
            all.push_back(light.get());
            lights.push_back(holds < 0 ? nullptr : std::make_shared<SceneLight>(light));
        }
        const auto kept = lights;

        std::vector<Light*> removed;
        Fixes::ForgottenShadowLight::detail::RemoveForgotten(lights, [&](Light* a_light) {
            removed.push_back(a_light);
            if (a_removal == Removal::kTakesAtOnce)
                std::erase_if(lights, [&](const auto& a_entry) { return a_entry && a_entry->light.get() == a_light; });
            else if (a_removal == Removal::kTakesAll)
                lights.clear();
        });

        if (removed.size() != a_wanted.size())
            throw std::runtime_error(a_name + ": wrong number of lights removed");
        for (std::size_t i = 0; i < removed.size(); ++i) {
            if (removed[i] != all[a_wanted[i]])
                throw std::runtime_error(a_name + ": the wrong light was removed");
        }
    }
}

int main()
{
    try {
        Check({}, {}, Removal::kQueues, "no light");
        Check({ 1 }, { 0 }, Removal::kQueues, "one forgotten light");
        Check({ 2, 3 }, {}, Removal::kQueues, "every light held");
        Check({ 1, 2, 1 }, { 2, 0 }, Removal::kQueues, "first and last forgotten");
        Check({ 0, -1, 1 }, { 2 }, Removal::kQueues, "empty places");
        Check({ 1, 1, 2, 1 }, { 3, 1, 0 }, Removal::kTakesAtOnce, "a removal that takes the light at once");
        Check({ 1, 1, 1 }, { 2 }, Removal::kTakesAll, "a removal that empties the scene");
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
    return 0;
}
