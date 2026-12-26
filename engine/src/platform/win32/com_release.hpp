//! @file com_release.hpp
//! @copyright 2026 Taisei Hasegawa

#pragma once

#include <objbase.h>
#include <windows.h>

namespace sunny {

struct ComRelease {
  void operator()(IUnknown* object) const { object->Release(); }
};

}  // namespace sunny
