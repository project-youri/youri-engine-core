`compat/` is an include overlay put BEFORE the engine's own include path:
- `GL/glew.h`: GLEW -> OpenGL ES 3.x, plus desktop-GL names the engine uses (see comments).
- `WallpaperEngine/WebBrowser/WebBrowserContext.h`: empty stand-in for CEF (web wallpapers use the app's WebView).
Prefer an overlay header to a patch whenever a whole header can be replaced: overlays never conflict with upstream changes.
Patches (`../patches`) are for edits inside upstream files only.
Open decision: scripting (V8 in `Scripting/`, 23 files reach it from the render core) -> QuickJS port or Android V8 build.
