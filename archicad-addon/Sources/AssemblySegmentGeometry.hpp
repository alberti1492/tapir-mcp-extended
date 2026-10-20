#pragma once
#include "NativeElementCodecs.hpp"
#ifdef ServerMainVers_2900
namespace AssemblyGeometry {
using namespace NativeBinding;
template<class T> USize Capacity (T* data) { return data == nullptr ? 0 : BMGetPtrSize (reinterpret_cast<GSConstPtr> (data)) / sizeof (T); }
template<class T> T* Allocate (USize count) { return reinterpret_cast<T*> (BMAllocatePtr (count * sizeof (T), ALLOCATE_CLEAR, 0)); }
inline NativeError SplitScheme (const API_AssemblySegmentSchemeData& source, double fraction, API_AssemblySegmentSchemeData& left, API_AssemblySegmentSchemeData& right) {
 if (!std::isfinite (fraction) || fraction <= 0 || fraction >= 1) return NativeError ("fraction must be strictly between zero and one.");
 left = right = source;
 if (source.lengthType == APIAssemblySegment_Fixed) {
  if (!std::isfinite (source.fixedLength) || source.fixedLength <= 0) return NativeError ("Fixed segment length must be positive.");
  left.fixedLength = source.fixedLength * fraction; right.fixedLength = source.fixedLength - left.fixedLength;
 } else if (source.lengthType == APIAssemblySegment_Proportional) {
  if (!std::isfinite (source.lengthProportion) || source.lengthProportion <= 0) return NativeError ("Segment length proportion must be positive.");
  left.lengthProportion = source.lengthProportion * fraction; right.lengthProportion = source.lengthProportion - left.lengthProportion;
 } else return NativeError ("Unsupported segment length type.");
 return {};
}
template<class T> NativeError Split (T* source, UInt32 count, API_AssemblySegmentCutData* cuts, API_AssemblySegmentSchemeData* schemes, UInt32 index, double fraction, T*& target, API_AssemblySegmentCutData*& newCuts, API_AssemblySegmentSchemeData*& newSchemes) {
 if (count < 1 || count >= 1024 || index >= count || Capacity (source) < count || Capacity (cuts) < count + 1 || Capacity (schemes) < count) return NativeError ("Invalid or incomplete segment topology.");
 const auto& data = source[index].assemblySegmentData;
 if (!data.isHomogeneous || data.modelElemStructureType == API_ProfileStructure) return NativeError ("Split currently requires a homogeneous segment without a custom profile; taper/profile remapping is not implemented.");
 API_AssemblySegmentSchemeData left = {}, right = {};
 if (auto e = SplitScheme (schemes[index], fraction, left, right); e.HasValue ()) return e;
 target = Allocate<T> (count + 1); newCuts = Allocate<API_AssemblySegmentCutData> (count + 2); newSchemes = Allocate<API_AssemblySegmentSchemeData> (count + 1);
 if (target == nullptr || newCuts == nullptr || newSchemes == nullptr) return NativeError ("Cannot allocate split topology.");
 for (UIndex i = 0; i <= count; ++i) {
  const UIndex old = i <= index ? i : i - 1;
  target[i] = source[old]; newSchemes[i] = schemes[old];
 }
 target[index + 1].head.guid = APINULLGuid;
 newSchemes[index] = left; newSchemes[index + 1] = right;
 for (UIndex i = 0; i < count + 2; ++i) newCuts[i] = cuts[i <= index ? i : i - 1];
 newCuts[index + 1] = {}; newCuts[index + 1].cutType = APIAssemblySegmentCut_Horizontal;
 return {};
}
}
#endif
