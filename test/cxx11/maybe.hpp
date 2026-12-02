#ifndef YK_CATS_TEST_CXX11_MAYBE_HPP
#define YK_CATS_TEST_CXX11_MAYBE_HPP

#include <yk/cats.hpp>

#include <utility>

namespace yk_cats_test {

template<class T>
class maybe {
public:
  maybe() : has_value_(false), value_() {}
  explicit maybe(T value) : has_value_(true), value_(std::move(value)) {}

  bool has_value() const noexcept { return has_value_; }
  T const& value() const& noexcept { return value_; }
  T&& value() && noexcept { return std::move(value_); }

  friend bool operator==(maybe const& a, maybe const& b) { return a.has_value_ == b.has_value_ && (!a.has_value_ || a.value_ == b.value_); }

private:
  bool has_value_;
  T value_;
};

template<class T>
maybe<T> just(T value)
{
  return maybe<T>(std::move(value));
}

}  // namespace yk_cats_test

namespace yk {
namespace cats {

template<class T>
struct type_constructor_traits<yk_cats_test::maybe<T>> {
  using value_type = T;
  template<class U>
  using rebind = yk_cats_test::maybe<U>;
};

template<class T>
struct functor_traits<yk_cats_test::maybe<T>> {
  template<class Fn>
  static fmap_result_t<yk_cats_test::maybe<T>, Fn> fmap(yk_cats_test::maybe<T> const& fa, Fn const& f)
  {
    using result_type = fmap_result_t<yk_cats_test::maybe<T>, Fn>;
    return fa.has_value() ? result_type(f(fa.value())) : result_type();
  }
};

template<class T>
struct applicative_traits<yk_cats_test::maybe<T>> {
  static yk_cats_test::maybe<T> pure(T const& a) { return yk_cats_test::maybe<T>(a); }

  template<class FB, class Fn>
  static map2_result_t<yk_cats_test::maybe<T>, FB, Fn> map2(yk_cats_test::maybe<T> fa, FB fb, Fn const& f)
  {
    using result_type = map2_result_t<yk_cats_test::maybe<T>, FB, Fn>;
    return fa.has_value() && fb.has_value() ? result_type(f(std::move(fa).value(), std::move(fb).value())) : result_type();
  }
};

}  // namespace cats
}  // namespace yk

#endif  // YK_CATS_TEST_CXX11_MAYBE_HPP
