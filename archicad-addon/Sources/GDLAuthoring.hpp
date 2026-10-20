#pragma once
#include "NativeElementCodecs.hpp"
#include <cctype>
#ifdef ServerMainVers_2900
namespace GDLAuthoring {
using namespace NativeBinding;
inline NativeError Parameter (const GS::ObjectState& input, API_AddParType& out) {
 if (auto e = CheckNativeKeys (input, {"name", "description", "type", "value"}); e.HasValue ()) return e;
 GS::UniString name, type, description;
 if (!input.Get ("name", name) || name.IsEmpty () || name.GetLength () > 31 || !input.Get ("type", type)) return NativeError ("Invalid GDL parameter name/type.");
 const auto ascii = name.ToCStr (); const std::string key (ascii.Get ());
 if (key.size () != name.GetLength () || !(std::isalpha (static_cast<unsigned char> (key[0])) || key[0] == '_')) return NativeInvalid ("name");
 for (const char c : key) if (!(std::isalnum (static_cast<unsigned char> (c)) || c == '_') || static_cast<unsigned char> (c) > 127) return NativeInvalid ("name");
 std::string lower = key; for (char& c : lower) c = static_cast<char> (std::tolower (static_cast<unsigned char> (c)));
 if (lower == "a" || lower == "b") return NativeError ("A and B are set by the dedicated a/b fields.");
 out = {}; CHCopyC (key.c_str (), out.name); out.typeMod = 0;
 input.Get ("description", description); if (description.GetLength () >= sizeof (out.uDescname)/sizeof (GS::uchar_t)) return NativeInvalid ("description"); GS::ucscpy (out.uDescname, description.ToUStr ());
 if (type == "String") {
  GS::UniString value; if (!input.Get ("value", value) || value.GetLength () >= sizeof (out.value.uStr)/sizeof (GS::uchar_t)) return NativeInvalid ("value");
  out.typeID = APIParT_CString; GS::ucscpy (out.value.uStr, value.ToUStr ()); return {};
 }
 if (type == "Boolean") { bool value = false; if (!input.Get ("value", value)) return NativeInvalid ("value"); out.typeID = APIParT_Boolean; out.value.real = value ? 1 : 0; return {}; }
 if (type == "Integer") out.typeID = APIParT_Integer;
 else if (type == "Length") out.typeID = APIParT_Length;
 else if (type == "Angle") out.typeID = APIParT_Angle;
 else if (type == "RealNumber") out.typeID = APIParT_RealNum;
 else if (type == "Material") out.typeID = APIParT_Mater;
 else if (type == "BuildingMaterial") out.typeID = APIParT_BuildingMaterial;
 else if (type == "PenColor") out.typeID = APIParT_PenCol;
 else if (type == "FillPattern") out.typeID = APIParT_FillPat;
 else if (type == "LineType") out.typeID = APIParT_LineTyp;
 else if (type == "Profile") out.typeID = APIParT_Profile;
 else return NativeInvalid ("type");
 double value = 0; if (!input.Get ("value", value) || !std::isfinite (value)) return NativeInvalid ("value");
 if (out.typeID != APIParT_Length && out.typeID != APIParT_Angle && out.typeID != APIParT_RealNum && (value != std::trunc (value) || value < -2147483648.0 || value > 2147483647.0)) return NativeError ("Integer and attribute parameters require whole 32-bit numbers.");
 out.value.real = value; return {};
}
}
#endif
