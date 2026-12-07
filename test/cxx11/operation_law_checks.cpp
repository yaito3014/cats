#ifndef YK_CATS_TEST_MODULE
#  include <yk/cats/law_checks.hpp>
#endif

#if YK_CATS_CATCH2_MAJOR_VERSION < 3
#  include <catch2/catch.hpp>
#else
#  include <catch2/catch_test_macros.hpp>
#endif

#include <functional>

#ifdef YK_CATS_TEST_MODULE
import yk.cats;
#endif

namespace {

namespace cats = yk::cats;
namespace law_checks = yk::cats::law_checks;

struct add {
  constexpr unsigned operator()(unsigned a, unsigned b) const noexcept { return a + b; }
};

struct maximum {
  constexpr unsigned operator()(unsigned a, unsigned b) const noexcept { return a < b ? b : a; }
};

// declared selective, but a | b is neither a nor b when both have bits the other lacks
struct claims_selective_or {
  constexpr unsigned operator()(unsigned a, unsigned b) const noexcept { return a | b; }
};

// declared commutative
struct claims_commutative_subtract {
  constexpr unsigned operator()(unsigned a, unsigned b) const noexcept { return a - b; }
};

struct wrong_identity_add {
  constexpr unsigned operator()(unsigned a, unsigned b) const noexcept { return a + b; }
};

struct wrong_inverse_add {
  constexpr unsigned operator()(unsigned a, unsigned b) const noexcept { return a + b; }
};

}  // namespace

namespace yk {
namespace cats {

template<>
struct operation_laws<add, unsigned, instances::strict> : std::integral_constant<law_set, structures::commutative_group> {};

template<>
struct identity_element_traits<add, unsigned> {
  static constexpr unsigned identity_element(add const&) noexcept { return 0; }
};

template<>
struct inverse_traits<add, unsigned> {
  static constexpr unsigned inverse(add const&, unsigned x) noexcept { return 0u - x; }
};

template<>
struct operation_laws<maximum, unsigned, instances::strict> : std::integral_constant<law_set, structures::bounded_semilattice | laws::selective> {};

template<>
struct identity_element_traits<maximum, unsigned> {
  static constexpr unsigned identity_element(maximum const&) noexcept { return 0; }
};

template<>
struct operation_laws<claims_selective_or, unsigned, instances::strict> : std::integral_constant<law_set, structures::bounded_semilattice | laws::selective> {};

template<>
struct identity_element_traits<claims_selective_or, unsigned> {
  static constexpr unsigned identity_element(claims_selective_or const&) noexcept { return 0; }
};

template<>
struct operation_laws<claims_commutative_subtract, unsigned, instances::strict> : std::integral_constant<law_set, structures::commutative_magma> {};

template<>
struct operation_laws<wrong_identity_add, unsigned, instances::strict> : std::integral_constant<law_set, structures::commutative_monoid> {};

template<>
struct identity_element_traits<wrong_identity_add, unsigned> {
  static constexpr unsigned identity_element(wrong_identity_add const&) noexcept { return 1; }
};

template<>
struct operation_laws<wrong_inverse_add, unsigned, instances::strict> : std::integral_constant<law_set, structures::commutative_group> {};

template<>
struct identity_element_traits<wrong_inverse_add, unsigned> {
  static constexpr unsigned identity_element(wrong_inverse_add const&) noexcept { return 0; }
};

template<>
struct inverse_traits<wrong_inverse_add, unsigned> {
  static constexpr unsigned inverse(wrong_inverse_add const&, unsigned x) noexcept { return x; }
};

}  // namespace cats
}  // namespace yk

TEST_CASE("operation laws hold for lawful operations")
{
  CHECK(law_checks::operation_associativity(add(), 1u, 2u, 3u).holds());
  CHECK(law_checks::operation_left_identity(add(), 5u).holds());
  CHECK(law_checks::operation_right_identity(add(), 5u).holds());
  CHECK(law_checks::operation_left_inverse(add(), 5u).holds());
  CHECK(law_checks::operation_right_inverse(add(), 5u).holds());
  CHECK(law_checks::operation_commutativity(add(), 1u, 2u).holds());

  CHECK(law_checks::operation_idempotence(maximum(), 5u).holds());
  CHECK(law_checks::operation_selectivity(maximum(), 1u, 2u).holds());
  CHECK(law_checks::operation_selectivity(maximum(), 2u, 1u).holds());

  CHECK(law_checks::operation_associativity(std::plus<unsigned>(), 1u, 2u, 3u).holds());
  CHECK(law_checks::operation_left_inverse(std::bit_xor<unsigned>(), 5u).holds());
}

TEST_CASE("operation laws detect operations that break them")
{
  CHECK_FALSE(law_checks::operation_associativity(std::minus<int>(), 1, 2, 3).holds());
  CHECK_FALSE(law_checks::operation_commutativity(std::minus<int>(), 1, 2).holds());
  CHECK_FALSE(law_checks::operation_idempotence(add(), 5u).holds());
  CHECK_FALSE(law_checks::operation_selectivity(add(), 1u, 2u).holds());
  CHECK_FALSE(law_checks::operation_selectivity(claims_selective_or(), 1u, 2u).holds());

  CHECK_FALSE(law_checks::operation_left_identity(wrong_identity_add(), 5u).holds());
  CHECK_FALSE(law_checks::operation_right_identity(wrong_identity_add(), 5u).holds());
  CHECK_FALSE(law_checks::operation_left_inverse(wrong_inverse_add(), 5u).holds());
  CHECK_FALSE(law_checks::operation_right_inverse(wrong_inverse_add(), 5u).holds());
}

TEST_CASE("selectivity keeps the result and both candidates")
{
  auto const s = law_checks::operation_selectivity(claims_selective_or(), 1u, 2u);
  CHECK(s.value == 3u);
  CHECK(s.first == 1u);
  CHECK(s.second == 2u);
}

TEST_CASE("the declared laws hold for lawful operations")
{
  CHECK(law_checks::operation_declared_laws_hold<cats::instances::strict>(add(), 0u, 1u, 2u, 0u - 1u));
  CHECK(law_checks::operation_declared_laws_hold<cats::instances::strict>(maximum(), 0u, 1u, 2u));

  CHECK(law_checks::operation_declared_laws_hold(std::plus<unsigned>(), 0u, 1u, 2u, 0u - 1u));
  CHECK(law_checks::operation_declared_laws_hold(std::multiplies<unsigned>(), 0u, 1u, 3u, 0u - 1u));
  CHECK(law_checks::operation_declared_laws_hold(std::bit_and<unsigned>(), 0u, 1u, 6u, 0u - 1u));
  CHECK(law_checks::operation_declared_laws_hold(std::bit_or<unsigned>(), 0u, 1u, 6u, 0u - 1u));
  CHECK(law_checks::operation_declared_laws_hold(std::bit_xor<unsigned>(), 0u, 1u, 6u, 0u - 1u));
  CHECK(law_checks::operation_declared_laws_hold(std::bit_and<bool>(), false, true));
  CHECK(law_checks::operation_declared_laws_hold(std::plus<int>(), -2, 0, 3));
}

TEST_CASE("the declared laws detect a wrong declaration")
{
  CHECK_FALSE(law_checks::operation_declared_laws_hold<cats::instances::strict>(claims_selective_or(), 1u, 2u));
  CHECK_FALSE(law_checks::operation_declared_laws_hold<cats::instances::strict>(wrong_identity_add(), 5u));
  CHECK_FALSE(law_checks::operation_declared_laws_hold<cats::instances::strict>(wrong_inverse_add(), 5u));
}

TEST_CASE("the declared laws are checked at every choice of samples")
{
  // a - b == b - a when a == b, so only a choice other than the samples in order breaks commutativity
  CHECK(law_checks::operation_commutativity(claims_commutative_subtract(), 1u, 1u).holds());
  CHECK_FALSE(law_checks::operation_declared_laws_hold<cats::instances::strict>(claims_commutative_subtract(), 1u, 1u, 2u));
}

TEST_CASE("operation law checks are usable in constant expressions from C++11")
{
  STATIC_REQUIRE(law_checks::operation_associativity(add(), 1u, 2u, 3u).holds());
  STATIC_REQUIRE(law_checks::operation_left_identity(add(), 5u).holds());
  STATIC_REQUIRE(law_checks::operation_right_identity(add(), 5u).holds());
  STATIC_REQUIRE(law_checks::operation_left_inverse(add(), 5u).holds());
  STATIC_REQUIRE(law_checks::operation_right_inverse(add(), 5u).holds());
  STATIC_REQUIRE(law_checks::operation_commutativity(add(), 1u, 2u).holds());
  STATIC_REQUIRE(law_checks::operation_idempotence(maximum(), 5u).holds());
  STATIC_REQUIRE(law_checks::operation_selectivity(maximum(), 1u, 2u).holds());
  STATIC_REQUIRE(law_checks::operation_declared_laws_hold<cats::instances::strict>(add(), 0u, 1u, 2u, 0u - 1u));
  STATIC_REQUIRE(law_checks::operation_declared_laws_hold<cats::instances::strict>(maximum(), 0u, 1u, 2u));
  STATIC_REQUIRE(!law_checks::operation_declared_laws_hold<cats::instances::strict>(claims_commutative_subtract(), 1u, 1u, 2u));
}
