#pragma once
#include "CommandBase.hpp"
#include "MigrationHelper.hpp"
#include <cmath>
#include <cstring>
#include <initializer_list>
#include <limits>
#include <string>
#include <type_traits>

#ifdef ServerMainVers_2900
namespace NativeBinding {
using NativeError = GS::Optional<GS::UniString>;
inline NativeError NativeInvalid (const char* key) { return GS::UniString ("Invalid value for '") + key + "'."; }
inline NativeError PrefixNative (const char* key, const NativeError& error) { return GS::UniString (key) + ": " + error.Get (); }
inline NativeError CheckNativeKeys (const GS::ObjectState& os, std::initializer_list<const char*> keys)
{
    for (const GS::String& name : os.GetFieldNames ()) {
        bool found = false;
        for (const char* key : keys) if (name == key) { found = true; break; }
        if (!found) return GS::UniString ("Unknown or read-only field: ") + GS::UniString (name);
    }
    return {};
}
// ObjectState's generic Array<double> reader rejects integer-valued JSON lists.
// Heights and pattern sizes accept both integral and real JSON numbers.
class NativeNumberCollector : public GS::ObjectState::Processor {
public:
    GS::Array<double> values;
    bool failed = false;
    Int32 depth = 0;
    void IntFound (const GS::String&, Int64 value) override { values.Push (static_cast<double> (value)); }
    void UIntFound (const GS::String&, UInt64 value) override { values.Push (static_cast<double> (value)); }
    void RealFound (const GS::String&, double value) override { values.Push (value); }
    void BoolFound (const GS::String&, bool) override { failed = true; }
    void StringFound (const GS::String&, const GS::UniString&) override { failed = true; }
    bool ObjectFound (const GS::String&, const GS::ObjectState&) override { failed = true; return false; }
    bool ListFound (const GS::String&) override { return !failed; }
    void ListEntered (const GS::String&) override { if (++depth > 1) failed = true; }
    void ListExited (const GS::String&) override { --depth; }
};
inline bool GetNativeNumbers (const GS::ObjectState& os, const char* key, GS::Array<double>& values) {
    if (!os.IsList (key)) return false;
    NativeNumberCollector collector; os.Enumerate (key, collector);
    if (collector.failed) return false;
    values = collector.values; return true;
}
template<class T> void MarkNative (T& mask, bool& changed) { std::memset (&mask, 0xFF, sizeof (mask)); changed = true; }
template<class T, class Enable = void> struct NativeCodec;
template<class T> void AddNative (GS::ObjectState& os, const char* key, const T& value) { NativeCodec<T>::Add (os, key, value); }
template<class T> NativeError SetNative (const GS::ObjectState& os, const char* key, T& value, T& mask, bool& changed)
{ return NativeCodec<T>::Set (os, key, value, mask, changed); }

template<class T> struct NativeCodec<T, typename std::enable_if<std::is_integral<T>::value && !std::is_same<T, bool>::value>::type> {
    static void Add (GS::ObjectState& os, const char* key, const T& value) { os.Add (key, static_cast<Int64> (value)); }
    static NativeError Set (const GS::ObjectState& os, const char* key, T& value, T& mask, bool& changed) {
        if (!os.Contains (key)) return {};
        Int64 number = 0;
        if (!os.Get (key, number) || number < static_cast<Int64> (std::numeric_limits<T>::lowest ()) || number > static_cast<Int64> (std::numeric_limits<T>::max ())) return NativeInvalid (key);
        if (value == static_cast<T> (number)) return {};
        value = static_cast<T> (number); MarkNative (mask, changed); return {};
    }
};
template<> struct NativeCodec<bool> {
    static void Add (GS::ObjectState& os, const char* key, const bool& value) { os.Add (key, value); }
    static NativeError Set (const GS::ObjectState& os, const char* key, bool& value, bool& mask, bool& changed) {
        if (!os.Contains (key)) return {};
        bool supplied = false;
        if (!os.Get (key, supplied)) return NativeInvalid (key);
        if (supplied == value) return {};
        value = supplied; MarkNative (mask, changed); return {};
    }
};
template<> struct NativeCodec<double> {
    static void Add (GS::ObjectState& os, const char* key, const double& value) { os.Add (key, value); }
    static NativeError Set (const GS::ObjectState& os, const char* key, double& value, double& mask, bool& changed) {
        if (!os.Contains (key)) return {};
        double supplied = 0.0;
        if (!os.Get (key, supplied) || !std::isfinite (supplied)) return NativeInvalid (key);
        if (supplied == value) return {};
        value = supplied; MarkNative (mask, changed); return {};
    }
};
template<> struct NativeCodec<API_AttributeIndex> {
    static void Add (GS::ObjectState& os, const char* key, const API_AttributeIndex& value) { os.Add (key, GetAttributeIndex (value)); }
    static NativeError Set (const GS::ObjectState& os, const char* key, API_AttributeIndex& value, API_AttributeIndex& mask, bool& changed) {
        if (!os.Contains (key)) return {};
        Int32 index = 0;
        if (!os.Get (key, index)) return NativeInvalid (key);
        if (index == GetAttributeIndex (value)) return {};
        value = ACAPI_CreateAttributeIndex (index); MarkNative (mask, changed); return {};
    }
};
template<> struct NativeCodec<API_Guid> {
    static void Add (GS::ObjectState& os, const char* key, const API_Guid& value) { os.Add (key, APIGuidToString (value)); }
    static NativeError Set (const GS::ObjectState& os, const char* key, API_Guid& value, API_Guid& mask, bool& changed) {
        if (!os.Contains (key)) return {};
        GS::UniString text;
        if (!os.Get (key, text)) return NativeInvalid (key);
        const auto supplied = APIGuidFromString (text.ToCStr ());
        if (supplied == APINULLGuid && text != "00000000-0000-0000-0000-000000000000") return NativeInvalid (key);
        if (supplied == value) return {};
        value = supplied; MarkNative (mask, changed); return {};
    }
};
template<class T, USize N> struct NativeCodec<T[N]> {
    static void Add (GS::ObjectState& os, const char* key, const T (&value)[N]) {
        GS::ObjectState child;
        for (UIndex i = 0; i < N; ++i) { const auto index = GS::String (std::to_string (i).c_str ()); AddNative (child, index.ToCStr (), value[i]); }
        os.Add (key, child);
    }
    static NativeError Set (const GS::ObjectState& os, const char* key, T (&value)[N], T (&mask)[N], bool& changed) {
        if (!os.Contains (key)) return {};
        const GS::ObjectState* child = os.Get (key);
        if (child == nullptr) return NativeInvalid (key);
        for (const auto& field : child->GetFieldNames ()) {
            bool found = false;
            for (UIndex i = 0; i < N; ++i) if (field == GS::String (std::to_string (i).c_str ())) { found = true; break; }
            if (!found) return GS::UniString ("Fixed array index out of range: ") + GS::UniString (field);
        }
        for (UIndex i = 0; i < N; ++i) {
            const auto index = GS::String (std::to_string (i).c_str ());
            if (auto error = SetNative (*child, index.ToCStr (), value[i], mask[i], changed); error.HasValue ()) return PrefixNative (key, error);
        }
        return {};
    }
};
template<class T> struct NativeOptionalCodec {
    static void Add (GS::ObjectState& os, const char* key, const APIOptional<T>& value) {
        GS::ObjectState child ("overridden", value.hasValue);
        if (value.hasValue) AddNative (child, "value", value.value);
        os.Add (key, child);
    }
    static NativeError Set (const GS::ObjectState& os, const char* key, APIOptional<T>& value, APIOptional<T>& mask, bool& changed) {
        if (!os.Contains (key)) return {};
        const GS::ObjectState* child = os.Get (key);
        if (child == nullptr) return NativeInvalid (key);
        if (auto error = CheckNativeKeys (*child, {"overridden", "value"}); error.HasValue ()) return error;
        const bool wasOverridden = value.hasValue;
        bool optionalChanged = false;
        if (auto error = SetNative (*child, "overridden", value.hasValue, mask.hasValue, optionalChanged); error.HasValue ()) return error;
        if (!value.hasValue && child->Contains ("value")) return NativeError ("A disabled override must not supply a value.");
        if (!wasOverridden && value.hasValue && !child->Contains ("value")) return NativeError ("Enabling an override requires a value.");
        if (auto error = SetNative (*child, "value", value.value, mask.value, optionalChanged); error.HasValue ()) return error;
        if (optionalChanged) MarkNative (mask, changed);
        return {};
    }
};
template<> struct NativeCodec<API_OverriddenAttribute> : NativeOptionalCodec<API_AttributeIndex> {};
template<> struct NativeCodec<API_OverriddenPen> : NativeOptionalCodec<short> {};

#include "NativeElementBindings.inc"
}
#endif
