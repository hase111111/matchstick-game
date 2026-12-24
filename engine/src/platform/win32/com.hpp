#pragma once

#include <windows.h>
#include <objbase.h>

namespace sunny {

struct ComApartment {
  HRESULT result = CoInitializeEx(nullptr, COINIT_MULTITHREADED);

  ~ComApartment() {
    if (SUCCEEDED(result)) {
      CoUninitialize();
    }
  }
};

struct ComRelease {
  void operator()(IUnknown* object) const { object->Release(); }
};

}  // namespace sunny
