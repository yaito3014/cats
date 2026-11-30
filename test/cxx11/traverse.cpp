#include <yk/cats.hpp>

#if YK_CATS_CATCH2_MAJOR_VERSION < 3
#  include <catch2/catch.hpp>
#else
#  include <catch2/catch_test_macros.hpp>
#endif

#include <functional>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

namespace {

namespace cats = yk::cats;
namespace structures = yk::cats::structures;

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

// Counts copies, so that tests can tell whether traverse moves its accumulator.
struct copy_counter {
  int* copies;
  explicit copy_counter(int* c) : copies(c) {}
  copy_counter(copy_counter const& other) : copies(other.copies) { ++*copies; }
  copy_counter(copy_counter&&) = default;
  copy_counter& operator=(copy_counter const& other)
  {
    copies = other.copies;
    ++*copies;
    return *this;
  }
  copy_counter& operator=(copy_counter&&) = default;
};

struct maximum {
  constexpr unsigned operator()(unsigned a, unsigned b) const noexcept { return a < b ? b : a; }
  constexpr unsigned query(cats::identity_element_t<unsigned>) const noexcept { return 0; }
};

}  // namespace

namespace yk {
namespace cats {

template<class T>
struct type_constructor_traits<maybe<T>> {
  using value_type = T;
  template<class U>
  using rebind = maybe<U>;
};

template<class T>
struct functor_traits<maybe<T>> {
  template<class Fn>
  static fmap_result_t<maybe<T>, Fn> fmap(maybe<T> const& fa, Fn const& f)
  {
    using result_type = fmap_result_t<maybe<T>, Fn>;
    return fa.has_value() ? result_type(f(fa.value())) : result_type();
  }
};

template<class T>
struct applicative_traits<maybe<T>> {
  static maybe<T> pure(T const& a) { return maybe<T>(a); }

  template<class FB, class Fn>
  static map2_result_t<maybe<T>, FB, Fn> map2(maybe<T> fa, FB fb, Fn const& f)
  {
    using result_type = map2_result_t<maybe<T>, FB, Fn>;
    return fa.has_value() && fb.has_value() ? result_type(f(std::move(fa).value(), std::move(fb).value())) : result_type();
  }
};

template<>
struct operation_laws<maximum, unsigned, instances::strict> : std::integral_constant<law_set, structures::bounded_semilattice> {};

}  // namespace cats
}  // namespace yk

namespace {

maybe<int> positive(int x) { return x > 0 ? just(x) : maybe<int>(); }

std::vector<int> plus_minus(int x) { return std::vector<int>{x, -x}; }

long twice(int x) { return 2L * x; }

unsigned length(std::string const& s) { return static_cast<unsigned>(s.size()); }

}  // namespace

TEST_CASE("type_constructor_traits of std::vector")
{
  STATIC_REQUIRE(std::is_same<cats::value_type_t<std::vector<int>>, int>::value);
  STATIC_REQUIRE(std::is_same<cats::rebind_t<std::vector<int>, double>, std::vector<double>>::value);
}

TEST_CASE("fmap")
{
  CHECK(cats::fmap(std::vector<int>{1, 2, 3}, twice) == (std::vector<long>{2, 4, 6}));
  CHECK(cats::fmap(just(3), twice) == just(6L));
  CHECK(cats::fmap(maybe<int>(), twice) == maybe<long>());
}

TEST_CASE("fold_left visits elements in order")
{
  auto const append = [](std::string acc, int x) { return acc + std::to_string(x); };
  CHECK(cats::fold_left(std::vector<int>{1, 2, 3}, std::string(), append) == "123");
  CHECK(cats::fold_left(std::vector<int>{}, std::string("init"), append) == "init");
}

TEST_CASE("fold_map and fold combine with a monoid")
{
  std::vector<std::string> const words{"a", "bb", "ccc"};
  CHECK(cats::fold_map(std::plus<unsigned>(), words, length) == 6u);
  CHECK(cats::fold_map<std::plus<unsigned>>(words, length) == 6u);

  CHECK(cats::fold(std::multiplies<unsigned>(), std::vector<unsigned>{2, 3, 4}) == 24u);
  CHECK(cats::fold<std::multiplies<unsigned>>(std::vector<unsigned>{}) == 1u);

  // the identity element comes from the member query
  CHECK(cats::fold<maximum, cats::instances::strict>(std::vector<unsigned>{3, 9, 4}) == 9u);
  CHECK(cats::fold<maximum, cats::instances::strict>(std::vector<unsigned>{}) == 0u);
}

TEST_CASE("pure and map2")
{
  CHECK(cats::pure<std::vector<int>>(1) == (std::vector<int>{1}));
  CHECK(cats::pure<maybe<int>>(1) == just(1));

  // the applicative of std::vector takes the cartesian product
  CHECK(cats::map2(std::vector<int>{1, 2}, std::vector<int>{10, 20}, std::plus<int>()) == (std::vector<int>{11, 21, 12, 22}));

  CHECK(cats::map2(just(1), just(2), std::plus<int>()) == just(3));
  CHECK(cats::map2(just(1), maybe<int>(), std::plus<int>()) == maybe<int>());
}

TEST_CASE("traverse")
{
  CHECK(cats::traverse(std::vector<int>{1, 2, 3}, positive) == just(std::vector<int>{1, 2, 3}));
  CHECK(cats::traverse(std::vector<int>{1, -2, 3}, positive) == maybe<std::vector<int>>());
  CHECK(cats::traverse(std::vector<int>{}, positive) == just(std::vector<int>{}));

  CHECK(cats::traverse(std::vector<int>{1, 2}, plus_minus) == (std::vector<std::vector<int>>{{1, 2}, {1, -2}, {-1, 2}, {-1, -2}}));
  CHECK(cats::traverse(std::vector<int>{}, plus_minus) == (std::vector<std::vector<int>>{{}}));
}

TEST_CASE("traverse moves its accumulator through map2")
{
  int copies = 0;
  std::vector<copy_counter> const counters(3, copy_counter(&copies));
  copies = 0;
  auto const wrap = [](copy_counter const& c) { return just(c); };
  maybe<std::vector<copy_counter>> const result = cats::traverse(counters, wrap);
  REQUIRE(result.has_value());
  CHECK(result.value().size() == 3u);
  // one copy per element into just(c); the accumulated vector itself is never copied
  CHECK(copies == 3);
}

TEST_CASE("sequence")
{
  CHECK(cats::sequence(std::vector<maybe<int>>{just(1), just(2)}) == just(std::vector<int>{1, 2}));
  CHECK(cats::sequence(std::vector<maybe<int>>{just(1), maybe<int>()}) == maybe<std::vector<int>>());
  CHECK(cats::sequence(std::vector<std::vector<int>>{{1, 2}, {3}}) == (std::vector<std::vector<int>>{{1, 3}, {2, 3}}));
}
