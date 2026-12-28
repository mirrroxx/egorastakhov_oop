#include "attendance/Summary.h"

namespace attendance {

std::optional<double> Summary::attendancePercent() const {
    const double marked = static_cast<double>(present) + absent + excused;
    if (marked == 0) {
        return std::nullopt;
    }
    return 100.0 * present / marked;
}

} // namespace attendance
