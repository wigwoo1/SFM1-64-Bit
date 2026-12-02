#pragma once
#include <cmath>
#include <cstdint>
#include <limits>
#include <stdexcept>
// Reporting arithmetic only,not a clock implementation or caching policy.
// Original caller stores the first real clock result as float32 before
// subtracting it from the second result and truncating the signed seconds.
inline int32_t sourceWhitelistElapsedCandidate(double begin,double end){
 if(!std::isfinite(begin)||!std::isfinite(end)||begin<0||end<begin)throw std::invalid_argument("finite monotonic clock samples required");
 const float stored=static_cast<float>(begin);const double elapsed=end-double(stored);
 if(!std::isfinite(elapsed)||elapsed<double(INT32_MIN)||elapsed>double(INT32_MAX))throw std::out_of_range("elapsed reporting range unverified");
 return static_cast<int32_t>(elapsed);
}
