#pragma once

#include <functional>
#include <memory>
#include <mutex>
#include <typeindex>
#include <unordered_map>
#include <vector>

#include "context.h"
#include "events/event.h"

namespace appwindows::triggers {

using Invocation = std::function<void()>;
using ErasedHandler = std::function<void(const Context&, const Event&)>;

class Handlers {
 public:
  Handlers() = default;
  Handlers(const Handlers&) = delete;
  Handlers& operator=(const Handlers&) = delete;

  // Multiple callbacks can be registered for one concrete Event type.
  void register_handler(std::type_index event_type, ErasedHandler handler);

  // The returned invocation owns its context, event, and callback snapshot.
  [[nodiscard]] Invocation make_call(
      Context context, std::shared_ptr<const Event> event) const;

 private:
  mutable std::mutex mutex_;
  std::unordered_map<std::type_index, std::vector<ErasedHandler>> handlers_;
};

}  // namespace appwindows::triggers
