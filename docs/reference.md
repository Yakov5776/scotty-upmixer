# Presets and reconstruction record

## The two supported profiles

These are decoded values from the two binary presets in [assets](../assets). IDs are the serialized parameter identifiers. Descriptions refer to their use in this code.

| ID | Function | General | Movie |
| ---: | --- | ---: | ---: |
| 3 | Table-steered surround selector | 0 | 2 |
| 4 | Input crossover selector | 2 | 0 |
| 12 | Ambient extraction amount | 0.5 | 0.8 |
| 19 | Front/center tradeoff exponent | 1.7 | 1.5 |
| 25 | Surround high shelf, dB | 0 | −4.5 |
| 27 | Crossover frequency, Hz | 80 | 160 (bypassed) |
| 29 | Alternate center extraction | off | on |
| 30 | Alternate center amount, % | 75 (inactive) | 100 |
| 32 | LFE enabled | yes | no |
| 33 | LFE trim, dB | +6 | 0 (inactive) |

Both set frequency smoothing width (8) to 0.27 octaves, correlation time parameters (9/10) to 130/30 ms, leakage (11) to 0.2 and ambient cross-talk (13) to 0.9. The direct-gain time constant (15/16) varies from 50 to 40 ms between 500 and 5,000 Hz (17/18).

## File formats

Each preset is a binary property list. Its `data` value begins with a 12-byte prefix followed by 34 records, each a big-endian uint32 ID and an IEEE-754 binary32 value. The loader checks length, ID uniqueness, finite values and supported layout selectors. The supplied profiles are the supported inputs. [Preset decoder](../audio/scotty/scotty_parameters.cpp)

The steering file starts with the eight ASCII bytes `SCTYTB01`, followed by two 91 × 81 arrays of little-endian binary32 values in phase-major order (front, then surround), and a 24-byte trailer. The reader validates the file size, magic and grid values. It ignores the trailer. At initialization it combines the two grids with preset-derived center and front weighting. [Table preparation](../audio/scotty/scotty_stft_upmixer.cpp)