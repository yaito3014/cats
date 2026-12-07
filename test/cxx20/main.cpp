#ifndef YK_CATS_TEST_MODULE
#  include <yk/cats.hpp>
#  include <yk/cats/law_checks.hpp>
#endif

#include <catch2/catch_test_macros.hpp>

#include <functional>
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

constexpr long twice(int x) { return 2L * x; }

constexpr maybe<int> positive(int x) { return x > 0 ? maybe<int>(x) : maybe<int>(); }

constexpr std::vector<int> plus_minus(int x) { return std::vector<int>{x, -x}; }

}  // namespace

TEST_CASE("the std::vector instances are usable in constant expressions")
{
  STATIC_REQUIRE(cats::fmap(std::vector<int>{1, 2, 3}, twice) == std::vector<long>{2, 4, 6});
  STATIC_REQUIRE(cats::fold<std::plus<unsigned>>(std::vector<unsigned>{1, 2, 3}) == 6u);
  STATIC_REQUIRE(cats::map2(std::vector<int>{1, 2}, std::vector<int>{10, 20}, std::plus<int>()) == std::vector<int>{11, 21, 12, 22});
  STATIC_REQUIRE(cats::traverse(std::vector<int>{1, 2}, positive) == just(std::vector<int>{1, 2}));
  STATIC_REQUIRE(cats::traverse(std::vector<int>{1, 2}, plus_minus) == std::vector<std::vector<int>>{{1, 2}, {1, -2}, {-1, 2}, {-1, -2}});
}

TEST_CASE("law checks on std::vector are usable in constant expressions")
{
  STATIC_REQUIRE(law_checks::functor_identity(std::vector<int>{1, 2}).holds());
  STATIC_REQUIRE(law_checks::applicative_associativity(std::vector<int>{1, 2}, std::vector<int>{3}, std::vector<int>{4, 5}).holds());
  STATIC_REQUIRE(law_checks::traverse_composition(std::vector<int>{1, -2}, positive, plus_minus).holds());
}
