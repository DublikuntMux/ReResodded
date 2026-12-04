#pragma once

#include <memory>

class LawnApp;

namespace Sexy {
class HTTPTransfer;
}

class UpdateChecker {
public:
  UpdateChecker();
  ~UpdateChecker();

  void Start(LawnApp &theApp, bool theManual);
  void Poll(LawnApp &theApp);

private:
  std::unique_ptr<Sexy::HTTPTransfer> mTransfer;
  bool mManual = false;
};
