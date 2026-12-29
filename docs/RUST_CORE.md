# Measurements on frame-rust @ c90a4f6 (host: Linux x86_64, Rust 1.91)

| Crate | Lines | Windows-specific code | Result on Linux |
|---|---|---|---|
| frame-pkg | 2.8k | none | compiles; 14 tests pass (after patch 0001) |
| frame-scene | 4.1k | 1 file (Steam library lookup, already `cfg(windows)`) | compiles; 8 tests pass |
| frame-script | 2.3k | none (uses `frame-audio`) | compiles; 20 tests pass |
| frame-audio | 1.7k | WASAPI capture, media sessions | needed stand-ins (patch 0001) |
| frame-render | 25k | 1 file (MP4 video textures via Media Foundation) | needed a stand-in (patch 0001) |
| frame-video | 1.1k | none (loads libmpv dynamically) | not checked yet |
| desktop-host, ui, web | 17k | all | not used on Android |

Patch 0001 also: enables wgpu's `gles` backend on Android, and fixes a portability bug in `.pkg` path checking
(`C:/x` was accepted as a relative path on non-Windows systems; the new check rejects ":" in any segment).

Not verified: the Android target itself (no NDK on the machine used), real scenes, GPU behaviour on phones.
