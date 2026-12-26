//! @file com_apartment.hpp
//! @copyright 2026 Taisei Hasegawa

#pragma once

#include <objbase.h>
#include <windows.h>

namespace sunny {

struct ComApartment {
  HRESULT result = CoInitializeEx(nullptr, COINIT_MULTITHREADED);

  ~ComApartment() {
    if (SUCCEEDED(result)) {
      CoUninitialize();
    }
  }
};

}  // namespace sunny
