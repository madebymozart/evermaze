# Evermaze

Evermaze is an offline-first luminous maze game for iOS and Android, with macOS as its primary development harness. The active game is built on Axmol 2.11.4 while the original Cocos2d-x 3.17 implementation remains recoverable from the `archive/cocos2d-x-3.17` tag.

## Identity

- Product and target: `Evermaze`
- Apple bundle ID: `com.mz3games.evermaze`
- Android application ID and namespace: `com.mz3games.evermaze`
- Engine: externally provisioned Axmol `2.11.4`
- Runtime services: none; saves and settings remain local

## First build

Install PowerShell 7, provision the pinned engine outside this repository, then run the macOS harness:

```sh
pwsh ./script/bootstrap_axmol.ps1
./script/build_and_run.sh
```

The bootstrap verifies Axmol's official release MD5 before extraction and exports the engine root for the current PowerShell process. You can override the cache with `-CacheRoot`; CI can pass `-Setup -Platform android` when Axmol's tool setup is required.

Run unit tests and content validation with:

```sh
./script/build_and_run.sh --verify
python3 ./tools/campaign/validate_campaign.py
```

Platform compile and packaging checks:

```sh
./script/build_ios.sh
./script/build_android.sh --release --aab
./script/verify_android_bundle.sh \
  proj.android/app/build/outputs/bundle/release/Evermaze-release.aab
```

## Repository layout

- `Source/`: C++20 game logic and Axmol presentation
- `Content/`: assets packaged into the app
- `ArtSource/`: new editable/master art tracked with Git LFS, not packaged
- `Tests/`: deterministic host-side tests
- `tools/campaign/`: TMX import, solving, and validation
- `docs/release/`: store copy, privacy declaration, credits, and signed-release handoff
- `xDesign/`, `xFmod/`, `xScripts/`, `xTexturePacker/`, `xTmx/`: historical creative sources, not shipped
- `docs/legacy/`: archival and migration notes

No Axmol checkout or submodule belongs in this repository. CMake and Gradle resolve the engine through `AX_ROOT`.
