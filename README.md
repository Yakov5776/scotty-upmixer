# Scotty upmixer

Scotty turns a stereo signal into six speaker feeds. Its output is the speaker bed that a headphone renderer can spatialize. You can inspect that bed directly, before room simulation, head tracking or binaural filtering.

The C++20 library processes one stereo frame per call and returns **L, R, C, LFE, Ls, Rs**. The included probe runs both the spectral processor and the time-domain filters without an audio device. The measurements below were made with this implementation. A sample-level comparison with Apple's Audio Unit remains open.

## Stereo to 5.1

Both presets use the same short-time Fourier transform (STFT) to measure stereo power and phase in each frequency bin.

```mermaid
flowchart TD
    stereo["48 kHz stereo L/R"]
    stereo -->|General| split["80 Hz crossover"]
    split -->|Low bands| bass["Sum L and R, apply LFE gain<br/>Delay 2,048 samples"]
    split -->|High bands| analysis["2,048-sample STFT · 1,024-sample hop<br/>Estimate direct and ambient energy"]
    stereo -->|Movie · full band| analysis

    analysis -->|General| general["Center from a weighted sum of L and R<br/>Surround from ambience alone"]
    analysis -->|Movie| movie["Extract shared center from the fronts<br/>Steer surround and extract ambience"]
    general --> synthesis["Inverse FFT and overlap-add"]
    movie --> synthesis

    synthesis -->|Fronts and center| bed["5.1 output<br/>L/R · C · LFE · Ls · Rs"]
    synthesis -->|Surround and ambience| filters["All-pass filters, high shelf and trim<br/>Sum contributions on each side"]
    filters -->|Ls and Rs| bed
    bass -->|LFE · General only| bed
```

Movie writes zero to LFE. Its surround path uses an ambient extraction amount of 0.8 and a −4.5 dB shelf at 7 kHz. General uses 0.5 and a flat shelf. [Signal path and equations](docs/signal-path.md)

## Build and run

Use CMake 3.20 or later and a C++20 compiler on a little-endian host. From the repository root:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

With Ninja or Make, run `./build/scotty-probe assets general` or substitute `movie`. With a Visual Studio generator the executable is `build/Release/scotty-probe.exe`.

## What the probe measures

Each input carries a common 60 Hz and 900 Hz tone. The left channel adds 1,140 Hz and the right adds 1,380 Hz. The probe allows half a second for the steering gains to settle, then reports linear RMS over the next half second. The common tones drive the center in both profiles. Only General sends the low band to LFE.

![Six-channel RMS levels for General and Movie](docs/figures/channel-levels.png)

| Preset | L | R | C | LFE | Ls | Rs |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| General | 0.035406 | 0.035462 | 0.105022 | 0.057112 | 0.000161 | 0.000109 |
| Movie | 0.035305 | 0.035326 | 0.141402 | 0 | 0.001971 | 0.001905 |

Values shown were measured on Windows x64 with GCC 11.2. The tests check finite output, channel activity, repeatability after reset and the first LFE impulse sample. [Probe source](examples/probe.cpp)

## Use the library

Link the CMake target `scotty` and include `scotty/scotty_upmixer.hpp`. Load one of the supplied presets and the matching tables during setup. Keep one processor per stream on the heap. Its FFT and overlap buffers are part of the instance.

```cpp
#include "scotty/scotty_upmixer.hpp"
#include <memory>

using namespace Apple;

auto openGeneral(const std::filesystem::path& assets) {
    auto preset = ScottyParameters::Load(assets / "aufx-scty-appl-headphone-general-stereo.aupreset");
    return std::make_unique<ScottyUpmixer>(preset, assets / "scotty-tables.bin");
}
// For each 48 kHz stereo frame, call mixer->Process(left, right).
// Call mixer->Reset() before processing a new, unrelated stream.
```

Output is floating-point and can exceed unity. The nominal transport delay is 2,048 samples (42.67 ms). An offline host can continue feeding silence after the input ends to collect the delayed signal and filter tails.

[Signal path and equations](docs/signal-path.md) · [Preset values, binary formats and provenance](docs/reference.md)
