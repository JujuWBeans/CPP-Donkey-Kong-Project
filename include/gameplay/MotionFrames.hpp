#pragma once

namespace motion_frames {
inline int walk(double seconds) { return static_cast<int>(seconds * 10.0); }
inline int climb(double seconds) { return static_cast<int>(seconds * 7.0); }
inline int kongTravel(double seconds) { return static_cast<int>(seconds * 8.0); }
}
