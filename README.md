# Keystone — mastering suite by Humble Bexar Audio (AU / VST3 / AUv3 for macOS, Windows and iOS)

An original mastering plug-in for the last slot on the master bus. Choose an **Era**, a **Genre** and a **Style** and Keystone builds a starting master from them: a gentle tone curve, bus glue, analog-style colour, a stereo width and a suggested loudness target. Then fine-tune with a **7-band EQ** (Freq, Q and Gain on every band), a **Stereo Spread** section (width in dB, vectorscope, phase LEDs) and a **Loudness** section (target LUFS, one-press MATCH, true-peak limiter).

![Keystone, Silver finish](docs/images/silver.png)

## How it works
Signal flow: **profile tone → your EQ → glue → era colour → stereo spread → loudness gain → true-peak limiter**.

- **Profile:** Era + Genre + Style each add small moves that sum together (tone limited to ±6 dB per band), then **Amount** (0–150 %) scales tone, glue, colour and width. Clicking a profile button also sets TARGET and MONO BASS to that combination's suggestion.
- **Equalizer:** 7 bands in 64-bit biquads, smoothed so moving knobs never clicks. Low is a low shelf, Air a high shelf, the rest are bells. They sit on top of the profile; the EQ screen shows the profile curve (dashed blue) and the total (amber).
- **Glue:** RMS compressor up to 2:1 with a 10 dB knee. Its threshold sits 3 dB above the music's 2-second average, so it does the same gentle 0.5–2 dB on quiet and loud mixes.
- **Colour:** Modern = clean, Vintage = tube (mostly 2nd harmonic), 70s = tape (mostly 3rd), 90s = console. Level-compensated, and it crossfades when you switch eras.
- **Stereo Spread:** mid/side width 0–200 % (times the profile's width), with a 24 dB/oct **Mono Bass** high-pass on the side signal. The readout shows the effective width as side gain in dB. The vectorscope is a goniometer, and the correlation meter drives three LEDs: **GOOD** (≥ +0.5), **MODERATE** (0 to +0.5), **OUT OF PHASE** (< 0).
- **Loudness:** GAIN drives a lookahead limiter (1.5 ms) whose detector is 8× oversampled, so **true peaks** stay under CEILING. **MATCH** listens to the output (ignoring silence and quiet passages) and moves GAIN until the music sits at TARGET, then stops itself after 30 s. Metering follows ITU-R BS.1770-4 / EBU R128: momentary, short-term, gated integrated and true peak.
- **Latency:** 1.5 ms + 12 samples (84 samples at 48 kHz), reported to the host. Bypass is a smooth crossfade against a latency-matched dry signal, and host bypass works the same way.

## Controls
| Section | Control | Range | What it does |
|---|---|---|---|
| Profile | **ERA** | Modern, Vintage, 70s, 90s | Tone, colour type, width, loudness offset |
| | **GENRE** | Rock, Grunge, Country, Pop, Classical, R&B, Jazz | Tone emphasis, glue, base loudness target, mono bass |
| | **STYLE** | Universal, Clear, Punch, Warm, Cinematic, Wide, Loud | Extra flavour on top |
| | **AMOUNT** | 0–150 % | Scales the whole profile; 0 % turns it off |
| EQ (×7) | **GAIN** | ±12 dB | Boost/cut |
| | **FREQ** | per band (below) | Centre or corner frequency |
| | **Q** | 0.20–4.00 | Bandwidth (on shelves, > 1 adds a bump/dip at the corner) |
| | **EQ ON** | on/off | Your bands on/off (the profile stays) |
| Stereo | **SPREAD** | 0–200 % | Width; 100 % = unchanged |
| | **MONO BASS** | OFF, 20–300 Hz | Keeps the lows centred |
| Loudness | **TARGET** | −24 to −6 LUFS | Integrated loudness to aim for |
| | **GAIN** | −12 to +24 dB | Drive into the limiter (set by MATCH) |
| | **CEILING** | −6 to 0 dBTP | Highest true peak out |
| | **MATCH / STOP** | button | Learn GAIN from the loudest section |
| | **RESET METER** | button | Restart integrated loudness and true-peak hold |
| — | **BYPASS** | on/off | Latency-matched bypass |
| — | **FINISH** | 8 round swatches, bottom left | Faceplate finish |
| — | **? INSTRUCTIONS** | button | Built-in instructions |

| Band | Shape | Range | Default |
|---|---|---|---|
| Low | low shelf | 20–400 Hz | 80 Hz |
| Low Mids | bell | 80 Hz–1 kHz | 250 Hz |
| Mids | bell | 250 Hz–3 kHz | 800 Hz |
| High Mids | bell | 800 Hz–6 kHz | 2.5 kHz |
| Presence | bell | 2–10 kHz | 5 kHz |
| Brightness | bell | 4–16 kHz | 9 kHz |
| Air | high shelf | 6–22 kHz | 15 kHz |

## The panel
The window is the Keystone faceplate (1400 × 900 at 100 %), a brushed-metal (or polished-enamel) plate drawn live in code with **Humble Bexar Audio** at the top right. On it: four Phillips screws, machined knob caps on black knurled skirts over printed scales with amber readouts, metal push buttons with built-in LEDs (amber = Era, red = Genre, blue = Style), black-glass screens (EQ curve with draggable band dots, active profile, vectorscope, loudness), LED-segment meters for output, limiter and glue gain reduction, and the three phase LEDs.

### Faceplate finishes
Choose a finish with the small round **FINISH** swatches at the **bottom left of the faceplate**: the selected circle gets an amber ring and its name appears beside the row. Right-clicking the faceplate or clicking the KEYSTONE logo gives the same choices. Six finishes are brushed metal; the two **Polished Enamel** finishes are smooth gloss paint with a clear-coat highlight and no brushed grain.

| Finish | Surface | Look | Lettering | Knob caps |
|---|---|---|---|---|
| **Silver** (default) | Brushed metal | Brushed aluminium | Black | Aluminium |
| **Gunmetal Blue** | Brushed metal | Dark blued steel | White | Blued steel |
| **Burnt Orange** | Brushed metal | Brushed burnt-orange metal | White | Bronze |
| **Vintage** | Brushed metal | Aged champagne brass, darker worn edges, light patina | Dark brown | Brass |
| **Glacier Blue** | Brushed metal | Light ice-blue brushed metal (`#65ABCE`) | Near-black | Cream enamel |
| **Pecan** | Brushed metal | Warm grey-brown brushed metal (`#745F53`) with a soft wood-like grain | Near-black | Aluminium |
| **Polished Enamel Cream** | Gloss enamel | Smooth cream paint (`#ECE2CB`), clear-coat shine | Dark brown | Chrome |
| **Polished Enamel Black** | Gloss enamel | Deep black paint (`#16171A`), clear-coat shine | Cream | Chrome |

| Silver | Gunmetal Blue |
|---|---|
| ![](docs/images/silver.png) | ![](docs/images/gunmetal-blue.png) |
| **Burnt Orange** | **Vintage** |
| ![](docs/images/burnt-orange.png) | ![](docs/images/vintage.png) |
| **Glacier Blue** | **Pecan** |
| ![](docs/images/glacier-blue.png) | ![](docs/images/pecan.png) |
| **Polished Enamel Cream** | **Polished Enamel Black** |
| ![](docs/images/enamel-cream.png) | ![](docs/images/enamel-black.png) |

The **HUMBLE BEXAR AUDIO** label at the top right starts with the Humble Bexar bear head (`Source/BexarLogo.h`, images in `Resources/logo`). It follows the finish: the cream-outline bear on Gunmetal Blue and Polished Enamel Black, the black-filled bear on the other six. The user guide shows the label on every finish (`docs/images/label-*.png`, cropped from 2× renders) and has the bear head icon centred at the top of its cover.

The finish is saved with the session (as a number: new finishes are only ever appended, so old sessions keep theirs), and the last one picked becomes the default for new instances (`~/Library/Application Support/Humble Bexar Audio/Keystone.settings`, or `%APPDATA%\Humble Bexar Audio\Keystone.settings` on Windows).

The plate texture is written pixel by pixel into a platform-independent software image, and the screenshot tool checks that each finish's plate colour matches its swatch, so the faceplate looks the same on macOS, iOS, Windows and Linux.

- **Knobs:** drag up/down, double-click to reset, click the number to type (frequencies accept `2.5k`).
- **EQ screen:** drag a numbered dot for freq + gain, scroll on it for Q, double-click to reset its gain.
- **Resizing:** drag the corner, 50 %–200 %, fixed proportions.
- **Changing the look:** finish colours are in `ui::palette()` in `PluginEditor.cpp`, the brushed texture in `ui::makeBrushedMetal()`, the gloss in `ui::makeEnamel()`, and every control position in `namespace geo` at the top of that file.

## User guide
`docs/Keystone User Guide.pdf` (built from the Frazzler guide's layout) covers installing on macOS, Windows and iOS, a quick start, the annotated panel, every control, the finishes, starting settings, troubleshooting, uninstalling and specifications. Both installers include it:
- **macOS:** `/Applications/Humble Bexar Audio/Keystone User Guide.pdf`
- **Windows:** `C:\Program Files\Humble Bexar Audio\Keystone\`, plus a Start menu shortcut

To change it, edit `docs/make_user_guide.py` and run `python3 docs/make_user_guide.py` (needs `pip install reportlab pillow`). Its screenshots are in `docs/images`; regenerate them with the screenshot tool (see *Tests and screenshots*).

## Build (macOS)
Requirements: Xcode with command-line tools, CMake 3.22+ (`brew install cmake`), and internet access the first time (JUCE 8.0.4 is downloaded automatically).

```bash
cd Keystone
cmake -B build -G Xcode
cmake --build build --config Release
```

The build copies the plug-in to `~/Library/Audio/Plug-Ins/Components/Keystone.component` (AU) and `~/Library/Audio/Plug-Ins/VST3/Keystone.vst3`. The standalone app is in `build/Keystone_artefacts/Release/Standalone/`.

The binary is universal (Apple Silicon + Intel) and runs on **macOS 10.13 High Sierra or later** (High Sierra, Mojave, Catalina, Big Sur, Monterey, Ventura, Sonoma, Sequoia and Tahoe). 10.13 is the oldest macOS that current Xcode can build for; the GitHub build checks the finished plug-in for it. The installer also opens on 10.13: it doesn't declare host architectures, because older versions of macOS Installer refuse packages that list Apple Silicon.

**Windows:** the same project builds the VST3 and standalone app with Visual Studio 2022 (`cmake -B build` then `cmake --build build --config Release`). AU is skipped automatically. To pick formats: `-DKEYSTONE_FORMATS="VST3;Standalone"`.

### Validate and load in Logic
```bash
auval -v aufx Kyst Hmbx
```
Restart Logic (or **Logic Pro → Settings → Plug-in Manager → Reset & Rescan Selection**), then **Audio FX → Audio Units → Humble Bexar Audio → Keystone** on the Stereo Out.

## Building for iPhone and iPad (AUv3)
Requirements: a Mac with Xcode and an Apple account in **Xcode › Settings › Accounts** (free works for your own devices; TestFlight/App Store need the paid program). Runs on **iOS / iPadOS 12+**.

```bash
cmake -B build-ios -G Xcode -DCMAKE_SYSTEM_NAME=iOS
open build-ios/Keystone.xcodeproj
```
1. Pick your team under **Signing & Capabilities** for **Keystone_Standalone** and **Keystone_AUv3** (if the bundle ID is taken, change `BUNDLE_ID` in `CMakeLists.txt`).
2. Run the **Keystone_Standalone** scheme on your device and open the app once.
3. Add it in GarageBand, Logic Pro for iPad, AUM or Cubasis: **Audio Units › Humble Bexar Audio › Keystone**.

Or: `TEAM_ID=ABCDE12345 ./installer/ios/build_ios.sh` (add `METHOD=app-store` for TestFlight). iOS has no installer files; apps reach other people only through TestFlight or the App Store.

## Starting points
- **Streaming single:** Modern / Pop / Clear, Amount 100 %, Target −14, Ceiling −1.0, MATCH on the last chorus.
- **Club pop:** Modern / Pop / Punch, Low +1 dB at 60 Hz, Mono Bass 120 Hz, Target −8 to −9.
- **Classic rock:** 70s / Rock / Warm, Low Mids −1 dB at 300 Hz, High Mids +1 dB at 2.5 kHz, Target −10.
- **Grunge:** 90s / Grunge / Loud, Amount 110 %, Low Mids −1.5 dB at 400 Hz, Target −8.5.
- **Jazz trio:** Vintage / Jazz / Universal, Amount 70 %, Target −16, Mono Bass off.
- **Orchestral / film:** Modern / Classical / Cinematic, Target −18 to −20.

## Tests and screenshots
The DSP core (`Source/KeystoneDSP.h`) is plain C++ with its own tests (3,982 checks): RBJ filter accuracy at three sample rates; every one of the 196 profile combinations within limits and neutral at Amount 0; loudness meter within 0.1 LU of BS.1770 reference tones (with gating); bit-transparent pass-through and exact latency from 44.1 to 192 kHz; each EQ band's measured gain; true peak ≤ ceiling + 0.3 dB (checked with an independent 16× interpolator) and sample peak never over the ceiling; MATCH landing within 0.8 LU at −14/−10/−8 LUFS and stopping itself at 30 s; mono at 0 % width, correlation for mono/uncorrelated/inverted signals, spread readout, mono bass removing 50 Hz side content by > 20 dB while keeping 1 kHz; harmonic signature of each era; glue staying gentle at −30, −18 and −10 dBFS; latency-matched bypass; and stability with extreme settings and parameter jumps from 22.05 to 192 kHz.

```bash
cmake -B build-tests -DKEYSTONE_TESTS_ONLY=ON && cmake --build build-tests && ./build-tests/keystone_tests
```

The faceplate screenshots in `docs/images` come from the real editor code: build with `-DKEYSTONE_SNAPSHOT=ON` and run `./build/keystone_snapshot docs/images` (it plays synthetic music through the processor, runs MATCH, then renders each finish). On a headless Linux machine, run it under `xvfb-run`.

## Making installers
**macOS:** after a Release build, `./installer/macos/make_installer.sh` creates `dist/Keystone-1.1.0-macOS.pkg` (AU, VST3, standalone app and user guide; **Customize** lets people choose). Unsigned it works, but other Macs need Control-click → Open or **Privacy & Security → Open Anyway**. To sign and notarize, set `APP_CERT`, `INST_CERT` and `NOTARY_PROFILE` (see the top of the script). The script is written for the bash 3.2 that ships with macOS: it uses no arrays, so it can't stop with an `unbound variable` error when signing is off, and it was run against stand-ins for `pkgbuild`, `productbuild`, `productsign`, `codesign` and `xcrun` both unsigned (no app) and signed + notarized (with app).

**Windows:** after a Release build, `iscc installer\windows\Keystone.iss` ([Inno Setup 6](https://jrsoftware.org/isinfo.php)) creates `dist\Keystone-1.1.0-Windows-Setup.exe` with the VST3, standalone app, user guide, Start menu shortcuts, before/after pages and an uninstaller.

## Building installers on GitHub (no Mac or PC needed)
The project lives at `humblebexaraudio/Keystone` on GitHub. `.github/workflows/build.yml` runs on every push: DSP tests, the user guide, then **Keystone-1.1.0-macOS.pkg** (universal, checked with auval, and checked that its Intel half runs on macOS 10.13), **Keystone-1.1.0-Windows-Setup.exe**, and an unsigned iOS compile check. Download them from the run's **Artifacts** on the **Actions** tab (or **Run workflow** by hand). Add the secrets listed at the top of the workflow to sign and notarize the Mac installer. The Windows installer is unsigned, so SmartScreen warns the first time (**More info → Run anyway**).

## Customizing
Company **Humble Bexar Audio** (manufacturer code `Hmbx`), plug-in code `Kyst`, set in `CMakeLists.txt`. Keep them the same in every version or hosts treat it as a different plug-in.

Sound tuning lives in `Source/KeystoneDSP.h`:
- `eraPart()`, `genrePart()`, `stylePart()`: each profile's tone, width, glue, drive, loudness target and mono bass
- `kGlueAboveAvgDb`, `kGlueKneeDb`, `kGlueReleaseMs`, `kGlueMaxGrDb`: glue behaviour
- `saturate()`: the four colour curves
- `kLookaheadMs`, `kLimReleaseMs`, `kTpSafetyDb`: limiter
- `onLoudnessStep()`: how MATCH listens and converges

## Source layout
| File | Purpose |
|---|---|
| `Source/KeystoneDSP.h` | Profiles, EQ, glue, colour, stereo, true-peak limiter, BS.1770 meter, MATCH, vectorscope buffer (no JUCE) |
| `Source/PluginProcessor.*` | Parameters, MATCH → GAIN, profile suggestions, finish, latency, bypass, state |
| `Source/PluginEditor.*` | Faceplate: brushed metal and polished enamel, eight finishes, knobs, LED buttons, screens, meters, phase LEDs, instructions |
| `tools/snapshot.cpp` | Renders the faceplate screenshots |
| `docs/make_user_guide.py` | Builds the user guide PDF |
| `installer/macos/`, `installer/windows/`, `installer/ios/` | Installer scripts and pages |
| `tests/core_test.cpp` | DSP tests |

## A note on naming
Mastering suites exist from several companies (for example iZotope Ozone). Keystone is an independent design; it doesn't use their names, artwork or code and isn't affiliated with them.
