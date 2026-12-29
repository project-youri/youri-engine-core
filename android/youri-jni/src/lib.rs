//! The engine library used by the app: version handshake, `.pkg` inspection and scene rendering (see `render`).
mod render;

use jni::objects::{JClass, JString};
use jni::sys::{jint, jstring};
use jni::JNIEnv;
use std::path::Path;

/// Must match `API_VERSION` in the app's `EngineManager`.
pub const ENGINE_API: i32 = 3;

/// `NativeEngine.apiVersion()`
#[no_mangle]
pub extern "system" fn Java_com_youki_engine_engine_NativeEngine_apiVersion(_env: JNIEnv, _class: JClass) -> jint {
    ENGINE_API
}

/// Number of entries and their names (one per line) in a `.pkg`, or a line starting with `error:`.
pub fn describe(path: &Path) -> String {
    match frame_pkg::pkg::PkgArchive::open(path) {
        Ok(pkg) => {
            let names: Vec<String> = pkg.entries().iter().map(|e| e.normalized_path.clone()).collect();
            format!("{}\n{}", names.len(), names.join("\n"))
        }
        Err(e) => format!("error: {e}"),
    }
}

/// `NativeEngine.inspectPackage(path)`
#[no_mangle]
pub extern "system" fn Java_com_youki_engine_engine_NativeEngine_inspectPackage<'a>(
    mut env: JNIEnv<'a>,
    _class: JClass<'a>,
    path: JString<'a>,
) -> jstring {
    let text = match env.get_string(&path) {
        Ok(p) => describe(Path::new(&String::from(p))),
        Err(e) => format!("error: {e}"),
    };
    env.new_string(text).map_or(std::ptr::null_mut(), |s| s.into_raw())
}

#[cfg(test)]
mod tests {
    #[test]
    fn missing_file_is_reported_not_panicked() {
        assert!(super::describe(std::path::Path::new("/nonexistent.pkg")).starts_with("error:"));
    }
}
