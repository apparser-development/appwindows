#pragma once

#include <functional>
#include <stdexcept>
#include <tuple>
#include <type_traits>
#include <utility>

#include "handlers.h"

namespace appwindows::triggers {
namespace detail {

template <class T>
struct CallableTraits : CallableTraits<decltype(&T::operator())> {};

template <class R, class... Args>
struct CallableTraits<R (*)(Args...)> {
  using Arguments = std::tuple<Args...>;
};

template <class C, class R, class... Args>
struct CallableTraits<R (C::*)(Args...) const> {
  using Arguments = std::tuple<Args...>;
};

template <class C, class R, class... Args>
struct CallableTraits<R (C::*)(Args...)> {
  using Arguments = std::tuple<Args...>;
};

template <class T>
inline constexpr bool is_window_ref_v =
    std::is_same_v<T, core::Window&> || std::is_same_v<T, const core::Window&>;
template <class T>
inline constexpr bool is_displays_ref_v =
    std::is_same_v<T, core::Displays&> || std::is_same_v<T, const core::Displays&>;
template <class T>
inline constexpr bool is_finder_ref_v =
    std::is_same_v<T, core::Finder&> || std::is_same_v<T, const core::Finder&>;

template <class T>
decltype(auto) dependency(const Context& context) {
  if constexpr (is_window_ref_v<T>) {
    if (!context.window) throw std::invalid_argument("Context.window is null");
    return static_cast<T>(*context.window);
  } else if constexpr (is_displays_ref_v<T>) {
    if (!context.displays) throw std::invalid_argument("Context.displays is null");
    return static_cast<T>(*context.displays);
  } else if constexpr (is_finder_ref_v<T>) {
    if (!context.finder) throw std::invalid_argument("Context.finder is null");
    return static_cast<T>(*context.finder);
  } else {
    static_assert(is_window_ref_v<T> || is_displays_ref_v<T> || is_finder_ref_v<T>,
                  "handler arguments must be EventType const& and core dependency references");
  }
}

template <class EventType, class Callable, class Tuple, std::size_t... I>
void invoke(Callable& callable, const Context& context, const Event& event,
            std::index_sequence<I...>) {
  const auto* typed_event = dynamic_cast<const EventType*>(&event);
  if (typed_event == nullptr) {
    throw std::invalid_argument("event type does not match registered handler");
  }
  std::invoke(callable, *typed_event,
              dependency<std::tuple_element_t<I + 1, Tuple>>(context)...);
}

template <class EventType, class Callable, class Tuple, std::size_t... I>
constexpr bool valid_arguments(std::index_sequence<I...>) {
  return std::is_same_v<std::tuple_element_t<0, Tuple>, const EventType&> &&
         ((is_window_ref_v<std::tuple_element_t<I + 1, Tuple>> ||
           is_displays_ref_v<std::tuple_element_t<I + 1, Tuple>> ||
           is_finder_ref_v<std::tuple_element_t<I + 1, Tuple>>) && ...);
}

}  // namespace detail

template <class EventType, class Callable>
ErasedHandler adapt_handler(Callable&& callable) {
  static_assert(std::is_base_of_v<Event, EventType>,
                "EventType must derive from Event");
  using Function = std::decay_t<Callable>;
  using Arguments = typename detail::CallableTraits<Function>::Arguments;
  static_assert(std::tuple_size_v<Arguments> >= 1,
                "handler must accept EventType const& as its first argument");
  static_assert(detail::valid_arguments<EventType, Function, Arguments>(
                    std::make_index_sequence<std::tuple_size_v<Arguments> - 1>{}),
                "unsupported handler signature");

  return [function = Function(std::forward<Callable>(callable))](
             const Context& context, const Event& event) mutable {
    detail::invoke<EventType, Function, Arguments>(
        function, context, event,
        std::make_index_sequence<std::tuple_size_v<Arguments> - 1>{});
  };
}

}  // namespace appwindows::triggers
