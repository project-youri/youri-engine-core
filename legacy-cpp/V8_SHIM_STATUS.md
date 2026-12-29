# V8-on-QuickJS shim (android/compat/v8.h) — work in progress

Goal: the engine's `Scripting/` layer compiles unchanged against QuickJS-ng (no rewrite, upstream merges stay easy).
QuickJS-ng pinned to the commit used here: 39a6f2e. Builds and runs on the host (tested), so the shim can be tested without Android.

Measured at v8.h v0: 2 of 15 Scripting files compile. Missing pieces (counts from the compile errors), in order of use:
- FunctionCallbackInfo (`info`), FunctionCallback, FunctionTemplate, ConstructorBehavior
- Exception::Error/TypeError/..., TryCatch (+Message)
- External (and Value::IsExternal), Private (4), PropertyCallbackInfo (4), accessors (SetAccessorProperty, SetNativeDataProperty)
- Object::New/Set/Get/Delete, Array, Function::Call, JSON::Parse/Stringify
- Module, ScriptCompiler::CompileModule, Script::Compile, ScriptOrigin
- ArrayBuffer, BackingStore, ArrayBufferView, ArrayBuffer::Allocator
- Isolate (GetCurrent, CreateParams, New, Scope), Context (New, Scope), Platform
- Watchdog: TerminateExecution -> JS_SetInterruptHandler

Loop: add pieces -> `tools/native_probe.py`-style compile of Scripting/ -> repeat; then a host test that runs real scene scripts.
