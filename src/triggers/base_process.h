#pragma once

#include <memory>

#include "context.h"
#include "handlers.h"

namespace appwindows::triggers {

class Process {
 public:
  virtual ~Process() = default;
  virtual void add_handlers(std::shared_ptr<Handlers> handlers) = 0;
  virtual void start(Context context) = 0;
  virtual void start_hidden(Context context) = 0;
  virtual void stop() = 0;
};

}  // namespace appwindows::triggers
