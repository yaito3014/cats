#ifndef YK_CATS_TEST_MODULE
#  include <yk/cats.hpp>
#  include <yk/cats/law_checks.hpp>
#endif

#include <catch2/catch_test_macros.hpp>

#include <functional>
#include <optional>
#include <type_traits>
#include <vector>

#ifdef YK_CATS_TEST_MODULE
import yk.cats;
#endif

namespace {

namespace cats = yk::cats;

constexpr std::optional<int> positive(int x) { return x > 0 ? std::optional<int>(x) : std::nullopt; }

std::vector<int> plus_minus(int x) { return std::vector<int>{x, -x}; }

}  // namespace

TEST_CASE("type_constructor_traits of std::optional")
{
  STATIC_REQUIRE(std::is_same_v<cats::value_type_t<std::optional<int>>, int>);
  STATIC_REQUIRE(std::is_same_v<cats::rebind_t<std::optional<int>, double>, std::optional<double>>);
}

TEST_CASE("functor, foldable and applicative instances of std::optional")
{
  CHECK(cats::fmap(std::optional<int>(3), [](int x) { return 2L * x; }) == std::optional<long>(6));
  CHECK(cats::fmap(std::optional<int>(), [](int x) { return 2L * x; }) == std::nullopt);

  CHECK(cats::fold<std::plus<unsigned>>(std::optional<unsigned>(5)) == 5u);
  CHECK(cats::fold<std::plus<unsigned>>(std::optional<unsigned>()) == 0u);

  CHECK(cats::pure<std::optional<int>>(1) == std::optional<int>(1));
  CHECK(cats::map2(std::optional<int>(1), std::optional<int>(2), std::plus<int>()) == std::optional<int>(3));
  CHECK(cats::map2(std::optional<int>(1), std::optional<int>(), std::plus<int>()) == std::nullopt);
}

TEST_CASE("traverse with std::optional")
{
  CHECK(cats::traverse(std::vector<int>{1, 2, 3}, positive) == std::optional<std::vector<int>>(std::vector<int>{1, 2, 3}));
  CHECK(cats::traverse(std::vector<int>{1, -2, 3}, positive) == std::nullopt);
  CHECK(cats::sequence(std::vector<std::optional<int>>{1, 2}) == std::optional<std::vector<int>>(std::vector<int>{1, 2}));

  CHECK(cats::traverse(std::optional<int>(1), plus_minus) == (std::vector<std::optional<int>>{1, -1}));
  CHECK(cats::traverse(std::optional<int>(), plus_minus) == (std::vector<std::optional<int>>{std::nullopt}));
}

TEST_CASE("std::optional satisfies the functor, applicative and traverse laws")
{
  namespace law_checks = yk::cats::law_checks;
  auto const twice = [](int x) { return 2L * x; };
  auto const plus_one = [](long x) { return x + 1; };

  for (std::optional<int> const& o : {std::optional<int>(1), std::optional<int>()}) {
    CHECK(law_checks::functor_identity(o).holds());
    CHECK(law_checks::functor_composition(o, twice, plus_one).holds());
    CHECK(law_checks::applicative_left_identity(o).holds());
    CHECK(law_checks::applicative_right_identity(o).holds());
    CHECK(law_checks::applicative_associativity(o, std::optional<int>(2), std::optional<int>(3)).holds());
    CHECK(law_checks::applicative_fmap(o, twice).holds());
    CHECK(law_checks::traverse_identity(o, twice).holds());
    CHECK(law_checks::traverse_composition(o, plus_minus, positive).holds());
    CHECK(law_checks::traverse_composition(o, positive, plus_minus).holds());
  }
  CHECK(law_checks::applicative_homomorphism<std::optional<int>>(1, 2L, std::plus<long>()).holds());
  CHECK(law_checks::traverse_composition(std::vector<int>{1, -2}, positive, plus_minus).holds());
}

TEST_CASE("traverse of std::optional is usable in constant expressions")
{
  STATIC_REQUIRE(cats::traverse(std::optional<int>(1), positive) == std::optional<std::optional<int>>(std::optional<int>(1)));
  STATIC_REQUIRE(cats::traverse(std::optional<int>(-1), positive) == std::nullopt);
  STATIC_REQUIRE(cats::traverse(std::optional<int>(), positive) == std::optional<std::optional<int>>(std::optional<int>()));
}
