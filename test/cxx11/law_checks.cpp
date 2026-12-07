#ifndef YK_CATS_TEST_MODULE
#  include <yk/cats/law_checks.hpp>
#endif

#if YK_CATS_CATCH2_MAJOR_VERSION < 3
#  include <catch2/catch.hpp>
#else
#  include <catch2/catch_test_macros.hpp>
#endif

#include <cstddef>
#include <functional>
#include <utility>
#include <vector>

#ifdef YK_CATS_TEST_MODULE
import yk.cats;
#endif

#include "../maybe.hpp"

namespace {

namespace cats = yk::cats;
namespace law_checks = yk::cats::law_checks;

using yk_cats_test::just;
using yk_cats_test::maybe;

// fmap reverses the order of the elements.
template<class T>
struct reversing {
  std::vector<T> elements;
  friend bool operator==(reversing const& a, reversing const& b) { return a.elements == b.elements; }
};

// map2 zips, but pure yields a single element instead of an unbounded repetition, and traverse visits the elements backwards.
template<class T>
struct short_zip {
  std::vector<T> elements;
  friend bool operator==(short_zip const& a, short_zip const& b) { return a.elements == b.elements; }
};

}  // namespace

namespace yk {
namespace cats {

template<class T>
struct type_constructor_traits<reversing<T>> {
  using value_type = T;
  template<class U>
  using rebind = reversing<U>;
};

template<class T>
struct functor_traits<reversing<T>> {
  template<class Fn>
  static fmap_result_t<reversing<T>, Fn> fmap(reversing<T> const& fa, Fn const& f)
  {
    fmap_result_t<reversing<T>, Fn> result;
    for (auto it = fa.elements.rbegin(); it != fa.elements.rend(); ++it) result.elements.push_back(f(*it));
    return result;
  }
};

template<class T>
struct type_constructor_traits<short_zip<T>> {
  using value_type = T;
  template<class U>
  using rebind = short_zip<U>;
};

template<class T>
struct functor_traits<short_zip<T>> {
  template<class Fn>
  static fmap_result_t<short_zip<T>, Fn> fmap(short_zip<T> const& fa, Fn const& f)
  {
    fmap_result_t<short_zip<T>, Fn> result;
    for (auto const& a : fa.elements) result.elements.push_back(f(a));
    return result;
  }
};

template<class T>
struct applicative_traits<short_zip<T>> {
  static short_zip<T> pure(T const& a) { return short_zip<T>{std::vector<T>(1, a)}; }

  template<class FB, class Fn>
  static map2_result_t<short_zip<T>, FB, Fn> map2(short_zip<T> fa, FB fb, Fn const& f)
  {
    map2_result_t<short_zip<T>, FB, Fn> result;
    for (std::size_t i = 0; i < fa.elements.size() && i < fb.elements.size(); ++i) result.elements.push_back(f(fa.elements[i], fb.elements[i]));
    return result;
  }
};

template<class T>
struct traversable_traits<short_zip<T>> {
  template<class Fn>
  static traverse_result_t<short_zip<T>, Fn> traverse(short_zip<T> const& fa, Fn const& f)
  {
    using result_type = traverse_result_t<short_zip<T>, Fn>;
    using fb_type = value_type_t<result_type>;
    result_type result = cats::pure<result_type>(fb_type());
    for (auto it = fa.elements.rbegin(); it != fa.elements.rend(); ++it) {
      result = cats::map2(std::move(result), f(*it), [](fb_type fb, value_type_t<fb_type> b) {
        fb.elements.push_back(std::move(b));
        return fb;
      });
    }
    return result;
  }
};

}  // namespace cats
}  // namespace yk

namespace {

constexpr long twice(int x) { return 2L * x; }

constexpr long plus_one(long x) { return x + 1; }

constexpr maybe<int> positive(int x) { return x > 0 ? just(x) : maybe<int>(); }

constexpr int add(int a, int b) { return a + b; }

std::vector<int> plus_minus(int x) { return std::vector<int>{x, -x}; }

// An applicative transformation from maybe to the cartesian std::vector.
struct maybe_to_vector {
  template<class T>
  std::vector<T> operator()(maybe<T> const& m) const
  {
    return m.has_value() ? std::vector<T>(1, m.value()) : std::vector<T>();
  }
};

// Not an applicative transformation: pure(a) becomes {a, a} rather than {a}.
struct maybe_to_vector_twice {
  template<class T>
  std::vector<T> operator()(maybe<T> const& m) const
  {
    return m.has_value() ? std::vector<T>(2, m.value()) : std::vector<T>();
  }
};

}  // namespace

TEST_CASE("functor laws hold for lawful instances")
{
  std::vector<int> const v{1, 2, 3};
  CHECK(law_checks::functor_identity(v).holds());
  CHECK(law_checks::functor_composition(v, twice, plus_one).holds());

  CHECK(law_checks::functor_identity(just(1)).holds());
  CHECK(law_checks::functor_identity(maybe<int>()).holds());
  CHECK(law_checks::functor_composition(just(1), twice, plus_one).holds());
}

TEST_CASE("functor laws detect an instance that reorders elements")
{
  reversing<int> const r{{1, 2}};
  CHECK_FALSE(law_checks::functor_identity(r).holds());
  CHECK_FALSE(law_checks::functor_composition(r, twice, plus_one).holds());
}

TEST_CASE("an equation keeps both sides")
{
  reversing<int> const r{{1, 2}};
  auto const e = law_checks::functor_identity(r);
  CHECK(e.lhs == (reversing<int>{{2, 1}}));
  CHECK(e.rhs == r);
}

TEST_CASE("applicative laws hold for lawful instances")
{
  std::vector<int> const v{1, 2};
  std::vector<int> const w{10, 20, 30};
  std::vector<int> const u{100};
  CHECK(law_checks::applicative_homomorphism<std::vector<int>>(1, 2L, std::plus<long>()).holds());
  CHECK(law_checks::applicative_left_identity(v).holds());
  CHECK(law_checks::applicative_right_identity(v).holds());
  CHECK(law_checks::applicative_associativity(v, w, u).holds());
  CHECK(law_checks::applicative_fmap(v, twice).holds());

  CHECK(law_checks::applicative_homomorphism<maybe<int>>(1, 2L, std::plus<long>()).holds());
  CHECK(law_checks::applicative_left_identity(just(1)).holds());
  CHECK(law_checks::applicative_right_identity(maybe<int>()).holds());
  CHECK(law_checks::applicative_associativity(just(1), just(2), maybe<int>()).holds());
  CHECK(law_checks::applicative_associativity(just(1), just(2), just(3)).holds());
  CHECK(law_checks::applicative_fmap(just(1), twice).holds());
}

TEST_CASE("applicative laws detect a zip whose pure is too short")
{
  short_zip<int> const z{{1, 2}};
  CHECK(law_checks::applicative_homomorphism<short_zip<int>>(1, 2, std::plus<int>()).holds());
  CHECK_FALSE(law_checks::applicative_left_identity(z).holds());
  CHECK_FALSE(law_checks::applicative_right_identity(z).holds());
  CHECK_FALSE(law_checks::applicative_fmap(z, twice).holds());
}

TEST_CASE("traverse laws hold for lawful instances")
{
  std::vector<int> const v{1, 2, 3};
  std::vector<int> const mixed{1, -2};
  CHECK(law_checks::traverse_identity(v, twice).holds());
  CHECK(law_checks::traverse_composition(v, positive, plus_minus).holds());
  CHECK(law_checks::traverse_composition(mixed, positive, plus_minus).holds());
  CHECK(law_checks::traverse_composition(mixed, plus_minus, positive).holds());
  CHECK(law_checks::traverse_naturality(v, positive, maybe_to_vector()).holds());
  CHECK(law_checks::traverse_naturality(mixed, positive, maybe_to_vector()).holds());
}

TEST_CASE("traverse laws detect a traversal that visits elements backwards")
{
  short_zip<int> const z{{1, 2}};
  CHECK_FALSE(law_checks::traverse_identity(z, twice).holds());
}

TEST_CASE("traverse naturality detects a transformation that is not applicative")
{
  CHECK_FALSE(law_checks::traverse_naturality(std::vector<int>{1, 2}, positive, maybe_to_vector_twice()).holds());
}

TEST_CASE("law checks are usable in constant expressions from C++11")
{
  STATIC_REQUIRE(law_checks::functor_identity(just(1)).holds());
  STATIC_REQUIRE(law_checks::functor_composition(just(1), twice, plus_one).holds());
  STATIC_REQUIRE(law_checks::applicative_homomorphism<maybe<int>>(1, 2, add).holds());
  STATIC_REQUIRE(law_checks::applicative_left_identity(just(1)).holds());
  STATIC_REQUIRE(law_checks::applicative_right_identity(just(1)).holds());
  STATIC_REQUIRE(law_checks::applicative_fmap(just(1), twice).holds());
  STATIC_REQUIRE(law_checks::traverse_identity(just(1), twice).holds());
  STATIC_REQUIRE(law_checks::traverse_composition(just(1), positive, positive).holds());
}
