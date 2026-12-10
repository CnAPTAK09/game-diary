#include "models/Platform.h"

#include <stdexcept>

namespace platforms {

const std::vector<Platform>& all() {
    static const std::vector<Platform> list = {
        Platform::PC, Platform::PlayStation, Platform::Xbox,
        Platform::NintendoSwitch, Platform::Mobile, Platform::Other};
    return list;
}

std::string toKey(Platform p) {
    switch (p) {
        case Platform::PC:             return "PC";
        case Platform::PlayStation:    return "PlayStation";
        case Platform::Xbox:           return "Xbox";
        case Platform::NintendoSwitch: return "NintendoSwitch";
        case Platform::Mobile:         return "Mobile";
        case Platform::Other:          return "Other";
    }
    return "Other";
}

std::string displayName(Platform p) {
    switch (p) {
        case Platform::NintendoSwitch: return "Nintendo Switch";
        case Platform::Mobile:         return "Мобільна";
        case Platform::Other:          return "Інше";
        default:                       return toKey(p);
    }
}

Platform fromKey(const std::string& key) {
    for (Platform p : all())
        if (toKey(p) == key) return p;
    throw std::invalid_argument("Невідома платформа: " + key);
}

} // namespace platforms
