# Spectral Balancer 1.1 • Dual build for SynthEdit 1.5 + 1.6

For existing v1.1 repositories add SE15/ (including SDK3_Source.zip), replace stage.py, README.md, BUILD_WORKFLOW_COPY.yml and **.github/workflows/build.yml**. The workflow copy in the root does not run. If using the GitHub web editor paste its contents into the actual workflow. Commit to main. One push builds both generations. The SDK3 jobs are independent of GMPI. Use a private repository and review the supplied SDK terms before redistribution.

## SynthEdit 1.5
Download SE15-Windows-x64 and extract both .sem files into the module directory configured in SynthEdit 1.5. Restart/rescan. Under Pandocrator DSP choose Adaptive Spectral Balancer 1.1 [SEM15] or Adaptive Spectral Balancer Fast 1.1 [SEM15]. On Mac extract the SE15-macOS tar archive with bundle structure intact. Combined artifact SpectralBalancer-WinMac includes SE15/Windows, SE15/macOS and SE16/Universal. SDK3 wrappers use the same Balancer/Engine.h, controls and latency as 1.6. Source only. Host verification pending.

## SynthEdit 1.6 and shared DSP notes

# Pandocrator Adaptive Spectral Balancer • 1.1 beta
Native SynthEdit 1.6 GMPI stereo processor. Separate float pins for your own controls. No GUI or SDK3 dependency.

## New in 1.1
Both processors are registered in one binary with new IDs. Keep 1.0 installed for old patches. Use a clean checkout for this version. Fast uses FFT 1024, hop 256, latency 1024 samples (21.33 ms at 48 kHz). Standard resolves low frequencies more finely. This is an independent power-based algorithm. It cannot infer whether a prominent note is musically intentional. No psychoacoustic loudness matching, limiter or sidechain.

| New float pin | Default | Meaning |
|---|---:|---|
| Peak Reduction % | 80 | 0–200, reduce local peaks |
| Detail Lift % | 45 | 0–200, raise moderately recessed content |
| Target Mix % | 0 | 0 local only, 100 original global slope algorithm, intermediate blends in dB |
| Contrast Threshold dB | 3 | 0–18, local dead zone |
| Transient Protect % | 70 | 0–100, weaken new local corrections during sudden energy rises |
| Bass Contour dB | 0 | -6 to 6, low shelf with opposing broad mid adjustment |

Local mode compares a 75 ms average with a line interpolated from surrounding bands on both sides. Smoothing adjusts neighborhood width. The positive gain guard fades out for weak FFT bins between -38 and -55 dB relative to the frame peak in local mode. Freeze locks the curve and guard. Bass Contour works independently of Target Mix but shares Amount, range and boost/cut limits. For the original slope behavior set Target Mix 100 and Bass Contour 0. For a gentle mix starting point use Standard, Amount 45, Peak Reduction 65, Detail Lift 30, Target Mix 0, attack 45, release 350, max boost 3 and max cut 5. Compare level-matched with the delayed Amount 0 signal.

## GitHub
Extract into a new repo root. Commit .github/workflows/build.yml too. If the browser skips .github, create that path using Add file > Create new file and paste the contents of BUILD_WORKFLOW_COPY.yml. Push or run Actions > Build Spectral Balancer > Run workflow. CMake 3.30+ fetches Jeff McClintock's GMPI main at the same resolved commit for both runners. The SHA is logged per run. Upstream changes can affect future builds.

Download SpectralBalancer-WinMac, unzip and extract the inner tar.gz. Copy the complete SE16/Universal/SpectralBalancer11SE16.gmpi directory into your configured modules folder and rescan/restart. For Windows alone you can instead extract modules-Windows > modules.tar.gz > SE16 and copy the single .gmpi file. Install only one copy. Mac build is unsigned by a Developer ID. Look under Pandocrator DSP > Adaptive Spectral Balancer 1.1 [GMPI16] or Adaptive Spectral Balancer Fast 1.1 [GMPI16].

## Wiring
Connect L and R, or feed mono to both. Standard FFT 4096, hop 1024, periodic Hann analysis and synthesis. Latency reported as 4096 samples (92.88/85.33/46.44/42.67 ms at 44.1/48/88.2/96 kHz). Check compensation with an impulse before mixing parallel paths. Keep outside feedback loops. For reverb, try after the wet return before the final mix. Leave output headroom, there is no limiter.

| Float pin | Default | Range / meaning |
|---|---:|---|
| Slope | -4.5 | -9 to +3 dB/oct, signed. 0 white, -3.01 pink, -6.02 brown |
| Amount | 65 | 0–100 percent of the bounded dB correction. Zero still has latency and trim |
| Smoothing | 0.5 | 0–3 oct, approximate triangular span on a 1/6 octave grid |
| Attack / Release | 120 / 650 | 5–5000 ms, growth / recovery of correction |
| Max Boost / Max Cut | 6 / 9 | 0–24 dB each, positive values |
| Low / High | 60 / 16000 | Hz, edges taper inside range. Low >= High releases correction |
| Stereo Link | 100 | 0 independent to 100 shared power analysis |
| Freeze | 0 | >=0.5 holds last estimated curve until released. Amount, limits and trim stay live. Reset clears capture |
| Trim | 0 | -24 to +12 dB |

For a subtle reverb starting point try Amount 30, smoothing 1, attack 250, release 1000, boost 3, cut 5, link 100. Let the sound settle before Freeze. Wait for smoothed gains to settle after changing controls.

The target is fitted to active mean power per equal-width FFT bin, with reduced influence from quiet bands. Inspect using averaged linear-bin power and +4.5 dB/oct display tilt. Summed octave bands give a different slope. Sparse material cannot fill missing frequencies. Low-end resolution is limited by sample rate / 4096. Very short response can cause pumping. No automatic loudness matching.

## Verification
Run g++ -O3 -std=c++17 tests/test.cpp -o response then ./response, or use tests/CMakeLists.txt. measured.txt is the standalone Linux run. The deterministic white-noise test uses Target Mix 100, Amount 100, limits 24, 120–14000 Hz, smoothing 1, attack/release 250 ms and link 100. Regression uses five DFT bins near 400, 800, 1600, 3200 and 6400 Hz over 160 frames after 80 warmup frames. Tolerance 0.65 dB/oct. The bypass test compares both channels against the delayed input. These tests do not load SynthEdit. Windows/macOS compilation and host loading require separate verification.

Build scaffolding adapted from the supplied Short Cabinet and Jeff example projects. See NOTICE.txt for the example license.

## Local tests
g++ -O3 -std=c++17 tests/local.cpp -o localtest then ./localtest. local.txt contains FFT size, sample rate, center tone offset in dB, mode (0 reduction alone, 1 lift alone, 2 both off), measured change in dB and peak residual after flushing. Fifteen stationary tones approximately 1/6 octave apart, center sample rate / 32. Amount 100, selected strength 100, Max Boost 8, Max Cut 9, attack 60 ms, release 160 ms. Test results are for these synthesized signals only. No listening test performed.
