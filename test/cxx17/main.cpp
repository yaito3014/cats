#include <yk/cats.hpp>

#include <catch2/catch_test_macros.hpp>

#include <functional>
#include <optional>
#include <type_traits>
#include <vector>

namespace {

namespace cats = yk::cats;

std::optional<int> positive(int x) { return x > 0 ? std::optional<int>(x) : std::nullopt; }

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
