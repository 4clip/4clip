#include "ObsCameraTypes.h"

#include <algorithm>
#include <cstring>

namespace take::ObsCameraTypes {

bool isCameraType(const char *unversionedId)
{
    if (!unversionedId)
        return false;
    return std::any_of(Unversioned.cbegin(), Unversioned.cend(),
                       [unversionedId](const char *type) { return std::strcmp(unversionedId, type) == 0; });
}

} // namespace take::ObsCameraTypes
