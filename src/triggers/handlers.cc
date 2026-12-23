#include "handlers.h"

#include <stdexcept>
#include <utility>

namespace appwindows::triggers {

void Handlers::register_handler(std::type_index event_type,
                                ErasedHandler handler) {
  if (!handler) {
    throw std::invalid_argument("handler callback is empty");
  }

  std::lock_guard<std::mutex> lock(mutex_);
  handlers_[event_type].push_back(std::move(handler));
}

Invocation Handlers::make_call(
    Context context, std::shared_ptr<const Event> event) const {
  if (!event) {
    throw std::invalid_argument("event is null");
  }

  std::vector<ErasedHandler> selected;
  const std::type_index event_type(typeid(*event));
  {
    std::lock_guard<std::mutex> lock(mutex_);
    const auto found = handlers_.find(event_type);
    if (found == handlers_.end()) {
      return {};
    }
    selected = found->second;
  }

  return [context = std::move(context), event = std::move(event),
          selected = std::move(selected)]() {
    for (const auto& handler : selected) {
      handler(context, *event);
    }
  };
}

}  // namespace appwindows::triggers
