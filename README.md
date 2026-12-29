# youri-engine-core

> Part of [Project Youri](https://github.com/project-youri). Independent project: not affiliated with Wallpaper Engine or its developers.

The rendering core of [Youri Engine](https://github.com/project-youri/youri-engine) for Android: a downstream port of
[frame-rust](https://github.com/aliumutidiz/frame-rust), a clean-room Wallpaper Engine-compatible engine written in Rust
(`MIT OR Apache-2.0`).

**Status: early work in progress, nothing here is released yet.**

## Why frame-rust (and not the C++ engine)
- Clean-room, permissive licence. The earlier plan (linux-wallpaperengine, GPL-3.0, C++) is kept in `legacy-cpp/`.
- Portable already: `pkg`, `scene`, `script` (QuickJS via `rquickjs`) and `render` (wgpu) contain almost no Windows code.
- Small: it targets low RAM and GPU use, which is what a phone needs.
- See `docs/RUST_CORE.md` for the measurements.

## How it works
- `UPSTREAM_SHA` pins an upstream commit. `patches/` are our changes on top (git patches). Nothing from upstream is copied here.
- Every Monday CI compares upstream HEAD with `UPSTREAM_SHA`. No change: nothing happens. Change: fetch, apply patches,
  cross-compile for Android, (later) sign and publish a release. If a patch fails, an issue is opened instead.

## Roadmap
1. Compile the portable crates for `aarch64-linux-android` in CI (patch 0001 makes them compile on Linux).
2. A `cdylib` crate with the JNI surface: surface in, scene path in, frames out.
3. wgpu on Android (Vulkan, GLES fallback): first scene on screen.
4. Audio (rodio/oboe), video textures, touch input; then replace the Kotlin scene engine in the app.

## Setup
Repository secret `ENGINE_SIGNING_KEY`: an Ed25519 private key (PEM). The app embeds the public key and verifies each release.
`openssl genpkey -algorithm ed25519 -out key.pem && openssl pkey -in key.pem -pubout -out pub.pem`
The app should bundle the latest release at build time; downloading native code at runtime is not allowed on Google Play.

## License
Copyright (c) 2026 mrYouki and Project Youri contributors, for our patches and build scripts.
Upstream code keeps its own authors and licence (`MIT OR Apache-2.0`, texts in `third_party/frame-rust/`).
Our part is GPL-3.0, see [LICENSE](LICENSE) and [NOTICE](NOTICE).
