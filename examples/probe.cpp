#include "scotty/scotty_upmixer.hpp"
#include <iostream>
#include <memory>
#include <iomanip>

using Apple::ScottyParameters;
using Apple::ScottyUpmixer;

// A period of 800 frames contains one cycle at 60 Hz and 15 at 900 Hz.
float tone(int frame, int cycles) {
    return float(std::sin(2 * std::numbers::pi * cycles * (frame % 800) / 800.));
}

int main(int argc, char **argv) try {
    if (argc != 3 || (std::string(argv[2]) != "general" && std::string(argv[2]) != "movie")) {
        std::cerr << "Usage: scotty-probe <asset-directory> <general|movie>\n";
        return 2;
    }
    const std::filesystem::path assets = argv[1];
    const std::string profile = argv[2];
    auto parameters = ScottyParameters::Load(
        assets / ("aufx-scty-appl-headphone-" + profile + "-stereo.aupreset"));
    auto mixer = std::make_unique<ScottyUpmixer>(parameters, assets / "scotty-tables.bin");
    using Energy = std::array<double, ScottyUpmixer::channels>;
    auto measure = [&] {
        Energy energy{};
        for (int frame = 0; frame < 48000; ++frame) {
            float common = .1f * (tone(frame, 1) + tone(frame, 15));
            auto output =
                mixer->Process(common + .05f * tone(frame, 19), common + .05f * tone(frame, 23));
            for (size_t ch = 0; ch < energy.size(); ++ch) {
                if (!std::isfinite(output[ch]))
                    throw std::runtime_error("Nonfinite output");
                if (frame >= 24000)
                    energy[ch] += double(output[ch]) * output[ch];
            }
        }
        return energy;
    };
    auto energy = measure();
    mixer->Reset();
    if (energy != measure())
        throw std::runtime_error("Reset changed the measurement");
    constexpr std::array names{"L", "R", "C", "LFE", "Ls", "Rs"};
    std::cout << "channel\trms\n" << std::fixed << std::setprecision(6);
    for (size_t ch = 0; ch < names.size(); ++ch) {
        std::cout << names[ch] << '\t' << std::sqrt(energy[ch] / 24000) << '\n';
        bool active = ch != 3 || profile == "general";
        if (active != (energy[ch] > 0))
            throw std::runtime_error("Unexpected channel activity");
    }
    mixer->Reset();
    for (size_t frame = 0; frame <= ScottyUpmixer::latency; ++frame) {
        auto output = mixer->Process(frame == 0 ? 1.f : 0.f, 0.f);
        bool expectBass = profile == "general" && frame == ScottyUpmixer::latency;
        if (expectBass != (output[3] != 0))
            throw std::runtime_error("LFE impulse timing");
    }
    return 0;
} catch (const std::exception &error) {
    std::cerr << error.what() << '\n';
    return 1;
}
