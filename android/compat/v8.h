// A small part of the V8 API, implemented on QuickJS-ng. Just enough for the engine's Scripting/ layer.
// Why: that layer is ~10k lines written against V8. Keeping it untouched means upstream updates still merge.
// Values are reference-counted handles, so Local<> / Global<> are plain copies and HandleScope does nothing.
#pragma once
extern "C" {
#include <quickjs.h>
}
#include <cstdint>
#include <cstring>
#include <memory>
#include <string>
#include <string_view>
#include <utility>

#define V8_MAJOR_VERSION 10   // the engine's "old V8" code paths (no External type tags)
#define V8_MINOR_VERSION 2

namespace v8 {
class Isolate; class Context; class Value; class Object; class Function; class Array; class String;

// ---- Maybe / MaybeLocal ------------------------------------------------------------------------
template <class T> class Maybe {
public:
    Maybe () = default;
    explicit Maybe (T v) : m_has (true), m_v (v) {}
    bool IsJust () const { return m_has; }
    bool IsNothing () const { return !m_has; }
    T FromJust () const { return m_v; }
    T FromMaybe (T d) const { return m_has ? m_v : d; }
    bool To (T* out) const { if (m_has) *out = m_v; return m_has; }
    T ToChecked () const { return m_v; }
private:
    bool m_has = false; T m_v {};
};
template <class T> Maybe<T> Just (T v) { return Maybe<T> (v); }

// ---- handles -----------------------------------------------------------------------------------
// Every handle owns one QuickJS reference to its value.
class Data {
public:
    Data () = default;
    Data (JSContext* c, JSValue v) : m_ctx (c), m_val (v) {}               // takes ownership of v
    Data (const Data& o) : m_ctx (o.m_ctx), m_val (o.m_ctx ? JS_DupValue (o.m_ctx, o.m_val) : JS_UNDEFINED) {}
    Data (Data&& o) noexcept : m_ctx (o.m_ctx), m_val (o.m_val) { o.m_ctx = nullptr; o.m_val = JS_UNDEFINED; }
    Data& operator= (Data o) { std::swap (m_ctx, o.m_ctx); std::swap (m_val, o.m_val); return *this; }
    ~Data () { if (m_ctx) JS_FreeValue (m_ctx, m_val); }
    JSContext* ctx () const { return m_ctx; }
    JSValue raw () const { return m_val; }
    JSValue dup () const { return m_ctx ? JS_DupValue (m_ctx, m_val) : JS_UNDEFINED; }
protected:
    JSContext* m_ctx = nullptr; JSValue m_val = JS_UNDEFINED;
};

template <class T> class Local {
public:
    Local () = default;
    template <class U> Local (const Local<U>& o) : m_h (static_cast<const Data&> (o.h ())) {}
    explicit Local (T h) : m_h (std::move (h)) {}
    bool IsEmpty () const { return m_h.ctx () == nullptr; }
    T* operator-> () { return &m_h; }
    const T* operator-> () const { return &m_h; }
    T* operator* () { return &m_h; }
    template <class U> Local<U> As () const { return Local<U> (U (static_cast<const Data&> (m_h))); }
    template <class U> static Local<T> Cast (Local<U> o) { return o.template As<T> (); }
    const T& h () const { return m_h; }
    template <class U> bool operator== (const Local<U>& o) const { return JS_VALUE_GET_PTR (raw ()) == JS_VALUE_GET_PTR (o.raw ()); }
    JSValue raw () const { return m_h.raw (); }
private:
    T m_h {};
};

template <class T> class MaybeLocal {
public:
    MaybeLocal () = default;
    MaybeLocal (Local<T> l) : m_l (std::move (l)) {}
    template <class U> MaybeLocal (Local<U> l) : m_l (std::move (l)) {}
    bool IsEmpty () const { return m_l.IsEmpty (); }
    bool ToLocal (Local<T>* out) const { *out = m_l; return !m_l.IsEmpty (); }
    Local<T> ToLocalChecked () const { return m_l; }
    Local<T> FromMaybe (Local<T> d) const { return m_l.IsEmpty () ? d : m_l; }
private:
    Local<T> m_l;
};

template <class T> class Global {   // a Persistent that resets itself; here simply an owned handle
public:
    Global () = default;
    Global (Isolate*, Local<T> l) : m_l (std::move (l)) {}
    void Reset () { m_l = Local<T> (); }
    void Reset (Isolate*, Local<T> l) { m_l = std::move (l); }
    bool IsEmpty () const { return m_l.IsEmpty (); }
    Local<T> Get (Isolate*) const { return m_l; }
private:
    Local<T> m_l;
};

class HandleScope { public: explicit HandleScope (Isolate*) {} };
enum class NewStringType { kNormal, kInternalized };
enum PropertyAttribute { None = 0, ReadOnly = 1, DontEnum = 2, DontDelete = 4 };

// ---- values ------------------------------------------------------------------------------------
class Value : public Data {
public:
    using Data::Data;
    Value (const Data& d) : Data (d) {}
    bool IsUndefined () const { return JS_IsUndefined (m_val); }
    bool IsNull () const { return JS_IsNull (m_val); }
    bool IsNullOrUndefined () const { return IsNull () || IsUndefined (); }
    bool IsBoolean () const { return JS_IsBool (m_val); }
    bool IsNumber () const { return JS_IsNumber (m_val); }
    bool IsInt32 () const { return JS_VALUE_GET_TAG (m_val) == JS_TAG_INT; }
    bool IsString () const { return JS_IsString (m_val); }
    bool IsObject () const { return JS_IsObject (m_val); }
    bool IsFunction () const { return JS_IsFunction (m_ctx, m_val); }
    bool IsArray () const { return JS_IsArray (m_val); }
    bool IsExternal () const;
    bool BooleanValue (Isolate*) const { return JS_ToBool (m_ctx, m_val) > 0; }
    double NumberValue () const { double d = 0; JS_ToFloat64 (m_ctx, &d, m_val); return d; }
    Maybe<double> NumberValue (Local<Context>) const { return Just (NumberValue ()); }
    int32_t Int32Value () const { int32_t i = 0; JS_ToInt32 (m_ctx, &i, m_val); return i; }
    Maybe<int32_t> Int32Value (Local<Context>) const { return Just (Int32Value ()); }
    uint32_t Uint32Value () const { uint32_t i = 0; JS_ToUint32 (m_ctx, &i, m_val); return i; }
    Maybe<bool> BooleanValueMaybe () const { return Just (JS_ToBool (m_ctx, m_val) > 0); }
    bool StrictEquals (Local<Value> o) const { return JS_IsStrictEqual (m_ctx, m_val, o.raw ()); }
};

class Primitive : public Value { public: using Value::Value; Primitive (const Data& d) : Value (d) {} };
class Boolean : public Primitive {
public:
    using Primitive::Primitive; Boolean (const Data& d) : Primitive (d) {}
    static Local<Boolean> New (Isolate* iso, bool b);
};
class Name : public Primitive { public: using Primitive::Primitive; Name (const Data& d) : Primitive (d) {} };
class String : public Name {
public:
    using Name::Name; String (const Data& d) : Name (d) {}
    static MaybeLocal<String> NewFromUtf8 (Isolate* iso, const char* data, NewStringType = NewStringType::kNormal, int length = -1);
    int Length () const;
    class Utf8Value {
    public:
        Utf8Value (Isolate*, Local<Value> v);
        ~Utf8Value ();
        char* operator* () { return m_s; }
        int length () const { return m_len; }
    private:
        JSContext* m_c = nullptr; const char* m_cs = nullptr; char* m_s = nullptr; int m_len = 0;
    };
};
class Number : public Primitive {
public:
    using Primitive::Primitive; Number (const Data& d) : Primitive (d) {}
    static Local<Number> New (Isolate* iso, double d);
    double Value () const { return NumberValue (); }
};
class Integer : public Number {
public:
    using Number::Number; Integer (const Data& d) : Number (d) {}
    static Local<Integer> New (Isolate* iso, int32_t v);
    static Local<Integer> NewFromUnsigned (Isolate* iso, uint32_t v);
    int64_t Value () const { return static_cast<int64_t> (NumberValue ()); }
};
Local<Primitive> Undefined (Isolate* iso);
Local<Primitive> Null (Isolate* iso);
}  // namespace v8
