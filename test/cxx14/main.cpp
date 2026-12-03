#include <yk/cats.hpp>
#include <yk/cats/law_checks.hpp>

#include "../maybe.hpp"

#include <catch2/catch_test_macros.hpp>

#include <functional>

namespace {

namespace cats = yk::cats;
namespace instances = yk::cats::instances;
namespace structures = yk::cats::structures;

template<class Op, class T, class Instances>
using declares = cats::detail::declares_laws<cats::operation_laws<Op, T, Instances>>;

}  // namespace

TEST_CASE("transparent operators")
{
  STATIC_REQUIRE(cats::operation_laws<std::plus<>, unsigned, instances::strict>::value == structures::commutative_group);
  STATIC_REQUIRE(cats::operation_laws<std::bit_or<>, unsigned long, instances::strict>::value == structures::bounded_semilattice);
  STATIC_REQUIRE(cats::operation_laws<std::multiplies<>, double, instances::lenient>::value == structures::commutative_monoid);

  // short + short is int, so the operation is not closed on short
  STATIC_REQUIRE(!declares<std::plus<>, short, instances::lenient>::value);
  STATIC_REQUIRE(!declares<std::bit_and<>, bool, instances::lenient>::value);

  STATIC_REQUIRE(cats::identity_element<unsigned>(std::bit_and<>{}) == ~0u);
}

TEST_CASE("power is a constant expression with the standard operations")
{
  STATIC_REQUIRE(cats::power(std::plus<>{}, 3u, 4) == 12u);
  STATIC_REQUIRE(cats::power(std::multiplies<int>{}, 3, 4) == 81);
  STATIC_REQUIRE(cats::power(std::plus<int>{}, 3, -4) == -12);
  STATIC_REQUIRE(cats::power<std::plus<>>(3u, 4) == 12u);
}

namespace {

using yk_cats_test::just;
using yk_cats_test::maybe;

constexpr long twice(int x) { return 2L * x; }

constexpr maybe<int> positive(int x) { return x > 0 ? maybe<int>(x) : maybe<int>(); }

}  // namespace

TEST_CASE("the functor hierarchy is usable in constant expressions")
{
  STATIC_REQUIRE(cats::fmap(just(3), twice) == just(6L));
  STATIC_REQUIRE(cats::fold_left(just(3), 1L, std::plus<long>()) == 4L);
  STATIC_REQUIRE(cats::fold_map(std::plus<long>(), just(3), twice) == 6L);
  STATIC_REQUIRE(cats::fold<std::plus<unsigned>>(just(5u)) == 5u);
  STATIC_REQUIRE(cats::fold<std::plus<unsigned>>(maybe<unsigned>()) == 0u);
  STATIC_REQUIRE(cats::pure<maybe<int>>(1) == just(1));
  STATIC_REQUIRE(cats::map2(just(1), just(2), std::plus<int>()) == just(3));
  STATIC_REQUIRE(cats::traverse(just(1), positive) == just(just(1)));
  STATIC_REQUIRE(cats::traverse(just(-1), positive) == maybe<maybe<int>>());
  STATIC_REQUIRE(cats::sequence(maybe<maybe<int>>()) == just(maybe<int>()));
}

TEST_CASE("law checks are usable in constant expressions")
{
  namespace law_checks = yk::cats::law_checks;
  STATIC_REQUIRE(law_checks::functor_identity(just(1)).holds());
  STATIC_REQUIRE(law_checks::functor_composition(just(1), twice, twice).holds());
  STATIC_REQUIRE(law_checks::applicative_homomorphism<maybe<int>>(1, 2, std::plus<int>()).holds());
  STATIC_REQUIRE(law_checks::applicative_left_identity(just(1)).holds());
  STATIC_REQUIRE(law_checks::applicative_right_identity(just(1)).holds());
  STATIC_REQUIRE(law_checks::applicative_associativity(just(1), just(2), just(3)).holds());
  STATIC_REQUIRE(law_checks::applicative_fmap(just(1), twice).holds());
  STATIC_REQUIRE(law_checks::traverse_identity(just(1), twice).holds());
  STATIC_REQUIRE(law_checks::traverse_composition(just(1), positive, positive).holds());
}
