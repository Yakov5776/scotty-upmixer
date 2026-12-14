# From stereo to a 5.1 bed

## Analysis

General first splits each input at 80 Hz. Its low bands take a separate path to LFE. The two high bands enter the spectral processor. Movie sends full-band stereo into that processor. The crossover cascades two first-order sections on each branch and inverts the second high-pass section. [Crossover](../audio/scotty/scotty_crossover.hpp)

Every 1,024 samples the processor analyzes a 2,048-sample frame with a periodic square-root Hann window. Bin spacing is 23.4375 Hz at 48 kHz. Steering covers bins 0 through 1,023. Nyquist passes through the two front channels only. Analysis and synthesis use the same window, so the products of overlapping windows sum to unity for an unmodified spectrum. [Frame processor](../audio/scotty/scotty_stft_upmixer.cpp)

## Estimating common and diffuse energy

For each bin Scotty measures left power, right power and complex cross-power. It averages all four real quantities across neighboring bins and successive frames. Frequency weights follow a Hann shape on a log-frequency axis, trim weights below 15% of the peak at either end, and normalize to unit sum. The band stops widening near 8 kHz. The temporal coefficient depends on the peak frequency weight, so each estimate reflects both the averaging bandwidth and the recent signal history.

Let `Pₗ` and `Pᵣ` denote the smoothed powers and `C` the smoothed product `conj(L) × R`. The smaller eigenvalue of the two-channel covariance matrix gives the ambient power estimate:

```text
A = max(0, (Pₗ + Pᵣ − √((Pₗ − Pᵣ)² + 4|C|²)) / 2)
```

With identical inputs the matrix has rank one and A is zero. With equal-power uncorrelated inputs, C tends toward zero and A approaches the power of either input. Opposite-polarity copies also give A near zero. Their cross-phase is near π, which matters in the *next* step. This is why coherence alone cannot identify a center source.

For each side the square root of its remaining power fraction gives a direct amplitude weight, e.g. `√(max(Pₗ − A, 0) / (Pₗ + ε))`. To form the two ambient signals, the processor weights each input by its estimated ambient fraction and subtracts a coherence-weighted contribution from the opposite input. The left branch uses conjugated coherence and the right branch uses coherence. Reversing the cross-power convention would change the phase of this subtraction.

## Steering and center extraction

The ratio of right to left direct power sets the horizontal lookup coordinate. A leak term blends some total power back into both sides of that ratio. The processor maps −40 to +40 dB onto 81 columns and the absolute cross-phase from 0° to 180° onto 91 rows. Lookup uses the nearest cell and mirrors the ratio coordinate for the left side.

![Front and surround lookup gains by power ratio and cross-phase](figures/steering-grids.png)

Read upward at 0 dB to follow a bin with equal power on both sides. As phase moves from 0° to 180°, the stored front gain falls from 1.00 to 0.13 and the surround gain rises from 0.01 to 0.73. These are the raw grids used by Movie. The following stages determine the final speaker levels.

General derives a center gain surface from phase and level agreement. A balanced, in-phase bin receives the largest center gain. The processor smooths six target gains over frequency and time, applies the front gains independently, and sums the two center contributions with a factor of 1/√2. Smoothing reduces abrupt changes in image position between frames.

Movie enables a second center algorithm. After front steering it forms the complex front sum, estimates a shared component using a quadratic root and weights it by the phase agreement between the fronts. It subtracts this component from both fronts and sends √2 times the extracted component to center, with the preset center trim. Movie also enables table-steered surround and raises the ambient amount from 0.5 to 0.8. [Processing and lookup code](../audio/scotty/scotty_stft_upmixer.cpp)

## Synthesis and routing

Eight internal slots carry front left, front right, center, a reserved bass slot, steered left/right surround and left/right ambience. Each synthesized slot uses inverse FFT, windowing and overlap-add. The four surround and ambience paths each pass through a cascade of 105-, 116- and 17-sample all-pass sections (coefficient 0.3), then a 7 kHz high shelf and a +3 dB trim. Each path has independent filter state.

The public adapter adds left ambience to left surround and right ambience to right surround. General disables the table-steered surround contribution, so its surround outputs still carry ambience. The General LFE path sums the two low bands, multiplies by √0.1 and the +6 dB LFE trim, then aligns that signal through a 2,048-sample delay. Movie outputs digital zero in that slot. These are pre-renderer levels. [Output adapter](../audio/scotty/scotty_upmixer.hpp) · [All-pass filter](../audio/dsp/allpass_comb.hpp)
