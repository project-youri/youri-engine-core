// Android overlay: CEF does not exist here. Web wallpapers are shown by the app's WebView instead.
#pragma once
namespace WallpaperEngine::WebBrowser {
class WebBrowserContext {
public:
    WebBrowserContext() = default;
    void update() {}
};
}
