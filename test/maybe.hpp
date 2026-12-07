#ifndef YK_CATS_TEST_MAYBE_HPP
#define YK_CATS_TEST_MAYBE_HPP

#ifndef YK_CATS_TEST_MODULE
#  include <yk/cats.hpp>
#endif

#include <utility>

#ifdef YK_CATS_TEST_MODULE
import yk.cats;
#endif

namespace yk_cats_test {

template<class T>
class maybe {
public:
  constexpr maybe() : has_value_(false), value_() {}
  constexpr explicit maybe(T value) : has_value_(true), value_(static_cast<T&&>(value)) {}

  constexpr bool has_value() const noexcept { return has_value_; }
  constexpr T const& value() const noexcept { return value_; }

  // Not a member: C++11 makes a constexpr member function const, which would forbid moving from value_.
  friend constexpr T&& take_value(maybe&& m) noexcept { return static_cast<T&&>(m.value_); }

  friend constexpr bool operator==(maybe const& a, maybe const& b) { return a.has_value_ == b.has_value_ && (!a.has_value_ || a.value_ == b.value_); }

private:
  bool has_value_;
  T value_;
};

template<class T>
constexpr maybe<T> just(T value)
{
  return maybe<T>(static_cast<T&&>(value));
}

template<class T>
struct make_just {
  template<class U>
  constexpr maybe<T> operator()(U const& x) const
  {
    return maybe<T>(x);
  }
};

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
  static constexpr fmap_result_t<yk_cats_test::maybe<T>, Fn> fmap(yk_cats_test::maybe<T> const& fa, Fn const& f)
  {
    return fa.has_value() ? fmap_result_t<yk_cats_test::maybe<T>, Fn>(f(fa.value())) : fmap_result_t<yk_cats_test::maybe<T>, Fn>();
  }
};

template<class T>
struct foldable_traits<yk_cats_test::maybe<T>> {
  template<class B, class Fn>
  static constexpr B fold_left(yk_cats_test::maybe<T> const& fa, B init, Fn const& f)
  {
    return fa.has_value() ? B(f(static_cast<B&&>(init), fa.value())) : init;
  }
};

template<class T>
struct applicative_traits<yk_cats_test::maybe<T>> {
  static constexpr yk_cats_test::maybe<T> pure(T const& a) { return yk_cats_test::maybe<T>(a); }

  template<class FB, class Fn>
  static constexpr map2_result_t<yk_cats_test::maybe<T>, FB, Fn> map2(yk_cats_test::maybe<T> fa, FB fb, Fn const& f)
  {
    return fa.has_value() && fb.has_value()
               ? map2_result_t<yk_cats_test::maybe<T>, FB, Fn>(f(take_value(static_cast<yk_cats_test::maybe<T>&&>(fa)), take_value(static_cast<FB&&>(fb))))
               : map2_result_t<yk_cats_test::maybe<T>, FB, Fn>();
  }
};

template<class T>
struct traversable_traits<yk_cats_test::maybe<T>> {
  template<class Fn>
  static constexpr traverse_result_t<yk_cats_test::maybe<T>, Fn> traverse(yk_cats_test::maybe<T> const& fa, Fn const& f)
  {
    using result_type = traverse_result_t<yk_cats_test::maybe<T>, Fn>;
    return fa.has_value() ? cats::fmap(f(fa.value()), yk_cats_test::make_just<value_type_t<value_type_t<result_type>>>())
                          : cats::pure<result_type>(value_type_t<result_type>());
  }
};

}  // namespace cats
}  // namespace yk

#endif  // YK_CATS_TEST_MAYBE_HPP
