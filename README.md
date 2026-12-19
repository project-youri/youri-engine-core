# youri-engine-core

> Part of [Project Youri](https://github.com/project-youri). Independent project: not affiliated with Wallpaper Engine or its developers.

Android build of linux-wallpaperengine (GPL-3.0). We keep **no copy** of upstream: `UPSTREAM_SHA` pins a commit,
`patches/*.patch` are our changes on top (git format-patch), `android/` is the NDK build.

Every Monday (and on demand): if upstream HEAD differs from `UPSTREAM_SHA` → clone it, apply patches →
build → sign → GitHub Release → update `UPSTREAM_SHA`. If a patch fails, an issue is opened and nothing is released.

Setup once: repository secret `ENGINE_SIGNING_KEY` (Ed25519 private key, PEM); the app embeds the public key.
`openssl genpkey -algorithm ed25519 -out key.pem && openssl pkey -in key.pem -pubout -out pub.pem`

The app should bundle the latest release at build time. Downloading code at runtime is not allowed on Google Play.


**Status: early work in progress, nothing here is released yet.**

## How it works
- `UPSTREAM_SHA` pins an upstream commit. `patches/` are our changes on top (git patches). `android/` has the NDK build and `android/compat/`, an include overlay (GLEW to OpenGL ES, a V8 API on top of QuickJS-ng).
- Every Monday CI compares upstream HEAD with `UPSTREAM_SHA`. No change: nothing happens. Change: fetch, apply patches, build, sign, publish a release. If a patch fails, an issue is opened instead.
- `tools/native_probe.py` compiles each engine file separately and reports what still blocks the Android build.

## Roadmap
1. Compile the render core with the NDK (GLES fixes, no GLFW/X11/CEF).
2. EGL output driver and a JNI bridge for the app.
3. QuickJS-backed V8 layer for SceneScript (`docs/V8_SHIM_STATUS.md`).
4. Audio (SDL2/AAudio) and video (libmpv).

## Setup
Repository secret `ENGINE_SIGNING_KEY`: an Ed25519 private key (PEM). The app embeds the public key and verifies each release.
`openssl genpkey -algorithm ed25519 -out key.pem && openssl pkey -in key.pem -pubout -out pub.pem`

The app should bundle the latest release at build time; downloading native code at runtime is not allowed on Google Play.

## License
Copyright (c) 2026 mrYouki and Project Youri contributors, for our patches, the compat layer and the build scripts.
Upstream code keeps its own authors and licence. GPL-3.0, see [LICENSE](LICENSE) and [NOTICE](NOTICE).
