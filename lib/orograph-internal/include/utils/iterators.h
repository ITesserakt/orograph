#ifndef OROGRAPH_ITERATORS_H
#define OROGRAPH_ITERATORS_H

#include <ranges>

namespace orograph::utils {
template <typename F> class from_fn_view : public std::ranges::view_interface<from_fn_view<F>> {
    using Result = std::invoke_result_t<F&>;
    using T = Result::value_type;
    static_assert(std::same_as<std::optional<T>, Result>, "Return type of the lambda should be an option");

    struct sentinel {};

    class iterator {
      public:
        using value_type = T;
        using difference_type = isize;

        decltype(auto) operator*() const { return *_parent->_current; }
        iterator& operator++() {
            _parent->_current = _parent->_callable();
            return *this;
        }
        void operator++(int) const { _parent->_current = _parent->_callable(); }
        bool operator==(sentinel) const { return !_parent->_current.has_value(); }
        explicit iterator(from_fn_view* parent) : _parent(parent) {}

      private:
        from_fn_view* _parent;
    };

  public:
    explicit from_fn_view(F fn) : _callable(std::move(fn)) {}
    iterator begin() {
        if (!_current.has_value())
            _current = _callable();
        return iterator{this};
    }
    [[nodiscard]] sentinel end() const noexcept { return sentinel{}; }

  private:
    F _callable;
    Result _current = std::nullopt;
};

template <std::invocable F> auto from_fn(F&& fn) { return from_fn_view<std::decay_t<F>>{std::forward<F>(fn)}; }

static_assert(std::ranges::input_range<decltype(from_fn([i = 0]() mutable { return std::optional{i++}; }))>);
} // namespace orograph::utils

#endif // OROGRAPH_ITERATORS_H
