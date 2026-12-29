//! A scene drawn with frame-render (wgpu) onto an Android `Surface`. One session per surface.
use frame_render::context::{Dx12PresentationMode, GpuContext, GpuContextConfig, GpuPowerProfile, GraphicsBackendPreference};
use frame_render::scene_renderer::{SceneMonitorSurface, SceneRenderer};
use frame_render::SceneAssetSource;
use jni::objects::{JObject, JString};
use jni::sys::{jboolean, jfloat, jint, jlong, jstring};
use jni::JNIEnv;
use raw_window_handle::{AndroidDisplayHandle, AndroidNdkWindowHandle, RawDisplayHandle, RawWindowHandle};
use std::collections::BTreeMap;
use std::ffi::c_void;
use std::panic::{catch_unwind, AssertUnwindSafe};
use std::path::Path;
use std::ptr::NonNull;
use std::sync::Mutex;

static LAST_ERROR: Mutex<String> = Mutex::new(String::new());

fn fail(message: impl Into<String>) {
    if let Ok(mut e) = LAST_ERROR.lock() {
        *e = message.into();
    }
}

#[cfg(target_os = "android")]
#[link(name = "android")]
extern "C" {
    fn ANativeWindow_fromSurface(env: *mut c_void, surface: *mut c_void) -> *mut c_void;
    fn ANativeWindow_release(window: *mut c_void);
}

/// Owns one reference to an `ANativeWindow`.
struct Window(NonNull<c_void>);

impl Window {
    #[cfg(target_os = "android")]
    fn from_surface(env: &JNIEnv, surface: &JObject) -> Option<Self> {
        // SAFETY: a live JNIEnv and a java.view.Surface object, as the JNI signature guarantees.
        let raw = unsafe { ANativeWindow_fromSurface(env.get_raw().cast(), surface.as_raw().cast()) };
        NonNull::new(raw).map(Self)
    }

    #[cfg(not(target_os = "android"))]
    fn from_surface(_env: &JNIEnv, _surface: &JObject) -> Option<Self> {
        None // only Android has these; the host build exists to type-check and test
    }
}

impl Drop for Window {
    fn drop(&mut self) {
        // SAFETY: we hold the reference taken in `from_surface`.
        #[cfg(target_os = "android")]
        unsafe {
            ANativeWindow_release(self.0.as_ptr());
        }
    }
}

/// Fields are dropped in this order: the window must outlive the surface that draws into it.
struct Session {
    renderer: SceneRenderer,
    surface: SceneMonitorSurface,
    gpu: GpuContext,
    _window: Window,
}

fn create(window: Window, scene: &str, assets: &str, props: &str, width: u32, height: u32) -> Result<Session, String> {
    let instance = wgpu::Instance::new(wgpu::InstanceDescriptor {
        backends: wgpu::Backends::VULKAN | wgpu::Backends::GL,
        flags: wgpu::InstanceFlags::default(),
        memory_budget_thresholds: wgpu::MemoryBudgetThresholds::default(),
        backend_options: wgpu::BackendOptions::default(),
        display: None,
    });
    let target = wgpu::SurfaceTargetUnsafe::RawHandle {
        raw_display_handle: Some(RawDisplayHandle::Android(AndroidDisplayHandle::new())),
        raw_window_handle: RawWindowHandle::AndroidNdk(AndroidNdkWindowHandle::new(window.0)),
    };
    // SAFETY: the window reference is kept in the Session for as long as the surface lives.
    let surface = unsafe { instance.create_surface_unsafe(target) }.map_err(|e| format!("surface: {e}"))?;
    let gpu = GpuContext::new(
        instance,
        Some(&surface),
        GpuContextConfig {
            backend: GraphicsBackendPreference::Vulkan,
            dx12_presentation: Dx12PresentationMode::HwndSwapchain,
            power_profile: GpuPowerProfile::LowPower,
            allow_software_fallback: false,
        },
    )
    .map_err(|e| format!("gpu: {e}"))?;
    let surface = SceneMonitorSurface::new(&gpu, surface, width, height).map_err(|e| format!("swapchain: {e}"))?;
    let assets_dir = (!assets.is_empty()).then(|| Path::new(assets));
    let source = SceneAssetSource::open(Path::new(scene), assets_dir).map_err(|e| format!("open scene: {e}"))?;
    // The user's own property values (user_props.json); a broken file just means "defaults".
    let overrides: BTreeMap<String, serde_json::Value> = serde_json::from_str(props).unwrap_or_default();
    let source = source.with_user_property_overrides(overrides);
    let renderer = SceneRenderer::load_for_viewport(&gpu, &source, surface.format(), Some((width, height)))
        .map_err(|e| format!("load scene: {e}"))?;
    Ok(Session { renderer, surface, gpu, _window: window })
}

fn text(env: &mut JNIEnv, value: &JString) -> Option<String> {
    env.get_string(value).ok().map(String::from)
}

/// `NativeEngine.create(surface, scenePath, assetsDir, userPropertiesJson, width, height)`: a handle, or 0 (see `lastError`).
#[no_mangle]
pub extern "system" fn Java_com_youki_engine_engine_NativeEngine_create<'a>(
    mut env: JNIEnv<'a>,
    _this: JObject<'a>,
    surface: JObject<'a>,
    scene: JString<'a>,
    assets: JString<'a>,
    props: JString<'a>,
    width: jint,
    height: jint,
) -> jlong {
    let (Some(scene), Some(assets), Some(props)) =
        (text(&mut env, &scene), text(&mut env, &assets), text(&mut env, &props))
    else {
        fail("bad arguments");
        return 0;
    };
    let Some(window) = Window::from_surface(&env, &surface) else {
        fail("no native window for this surface");
        return 0;
    };
    let (w, h) = (width.max(1) as u32, height.max(1) as u32);
    // A panic must never cross into Java: it would kill the whole app.
    match catch_unwind(AssertUnwindSafe(|| create(window, &scene, &assets, &props, w, h))) {
        Ok(Ok(session)) => Box::into_raw(Box::new(session)) as jlong,
        Ok(Err(e)) => {
            fail(e);
            0
        }
        Err(_) => {
            fail("the renderer crashed while loading this scene");
            0
        }
    }
}

/// `NativeEngine.render(handle, timeSeconds, cursorX, cursorY)`: cursor in 0..1, negative = none.
#[no_mangle]
pub extern "system" fn Java_com_youki_engine_engine_NativeEngine_render<'a>(
    _env: JNIEnv<'a>,
    _this: JObject<'a>,
    handle: jlong,
    time: jfloat,
    cursor_x: jfloat,
    cursor_y: jfloat,
) -> jboolean {
    // SAFETY: `handle` is 0 or a pointer returned by `create` and not yet destroyed (the Kotlin side owns it).
    let Some(session) = (unsafe { (handle as *const Session).as_ref() }) else {
        return 0;
    };
    let cursor = (cursor_x >= 0.0 && cursor_y >= 0.0).then_some((cursor_x, cursor_y));
    let drawn = catch_unwind(AssertUnwindSafe(|| {
        session.surface.render_scene_frame(&session.gpu, &session.renderer, time, cursor)
    }));
    match drawn {
        Ok(Ok(())) => 1,
        Ok(Err(e)) => {
            fail(format!("frame: {e}"));
            0
        }
        Err(_) => {
            fail("the renderer crashed while drawing");
            0
        }
    }
}

/// `NativeEngine.pointer(handle, down, clicked)`: the finger as the scene's pointer button.
#[no_mangle]
pub extern "system" fn Java_com_youki_engine_engine_NativeEngine_pointer<'a>(
    _env: JNIEnv<'a>,
    _this: JObject<'a>,
    handle: jlong,
    down: jboolean,
    clicked: jboolean,
) {
    // SAFETY: as in `render`.
    if let Some(session) = unsafe { (handle as *const Session).as_ref() } {
        session.renderer.set_pointer_buttons(down != 0, clicked != 0);
    }
}

/// `NativeEngine.resize(handle, width, height)`
#[no_mangle]
pub extern "system" fn Java_com_youki_engine_engine_NativeEngine_resize<'a>(
    _env: JNIEnv<'a>,
    _this: JObject<'a>,
    handle: jlong,
    width: jint,
    height: jint,
) {
    // SAFETY: as in `render`; calls come from the one render thread.
    if let Some(session) = unsafe { (handle as *mut Session).as_mut() } {
        let (w, h) = (width.max(1) as u32, height.max(1) as u32);
        session.surface.resize(&session.gpu, w, h);
    }
}

/// `NativeEngine.destroy(handle)`
#[no_mangle]
pub extern "system" fn Java_com_youki_engine_engine_NativeEngine_destroy<'a>(_env: JNIEnv<'a>, _this: JObject<'a>, handle: jlong) {
    if handle != 0 {
        // SAFETY: the pointer came from `Box::into_raw` in `create` and is destroyed exactly once.
        drop(unsafe { Box::from_raw(handle as *mut Session) });
    }
}

/// `NativeEngine.lastError()`
#[no_mangle]
pub extern "system" fn Java_com_youki_engine_engine_NativeEngine_lastError<'a>(env: JNIEnv<'a>, _this: JObject<'a>) -> jstring {
    let message = LAST_ERROR.lock().map(|e| e.clone()).unwrap_or_default();
    env.new_string(message).map_or(std::ptr::null_mut(), |s| s.into_raw())
}
