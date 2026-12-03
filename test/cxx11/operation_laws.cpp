#include <yk/cats.hpp>

#if YK_CATS_CATCH2_MAJOR_VERSION < 3
#  include <catch2/catch.hpp>
#else
#  include <catch2/catch_test_macros.hpp>
#endif

#include <climits>
#include <functional>

namespace {

namespace cats = yk::cats;
namespace instances = yk::cats::instances;
namespace structures = yk::cats::structures;

template<class Op, class T, class Instances>
using declares = cats::detail::declares_laws<cats::operation_laws<Op, T, Instances>>;

template<class Op, class T, class Instances>
constexpr cats::law_set laws_of()
{
  return cats::operation_laws<Op, T, Instances>::value;
}

struct concatenation {};

struct max_op {
  constexpr unsigned operator()(unsigned a, unsigned b) const noexcept { return a < b ? b : a; }
};

// Answers through member queries, which take precedence over the traits.
struct queried {
  constexpr unsigned query(cats::identity_element_t<unsigned>) const noexcept { return 1; }
  constexpr unsigned query(cats::inverse_t, unsigned x) const noexcept { return x + 1; }
};

struct generic_query {
  template<class T>
  constexpr T query(cats::identity_element_t<T>) const noexcept
  {
    return T(7);
  }
};

struct extended {
  using fallback = instances::lenient;
};

struct throwing_queried {
  unsigned query(cats::identity_element_t<unsigned>) const { return 0; }
  unsigned query(cats::inverse_t, unsigned x) const { return x; }
};

struct throwing_traits {};

struct throwing_conversion {
  operator unsigned() const { return 0; }
};

// The queries cannot throw, but converting their results to the carrier can.
struct converting_query {
  throwing_conversion query(cats::identity_element_t<unsigned>) const noexcept { return throwing_conversion(); }
  throwing_conversion query(cats::inverse_t, unsigned) const noexcept { return throwing_conversion(); }
};

struct converts_implicitly;

// Direct-initialization from converts_implicitly would pick the non-throwing explicit constructor, but returning one
// copy-initializes the carrier and so calls the potentially-throwing conversion function.
struct explicitly_constructible {
  explicitly_constructible() noexcept {}
  explicit explicitly_constructible(converts_implicitly const&) noexcept {}
};

struct converts_implicitly {
  operator explicitly_constructible() const { return explicitly_constructible(); }
};

struct explicit_constructor_query {
  converts_implicitly query(cats::identity_element_t<explicitly_constructible>) const noexcept { return converts_implicitly(); }
  converts_implicitly query(cats::inverse_t, explicitly_constructible const&) const noexcept { return converts_implicitly(); }
};

// Copying cannot throw but moving can, so only returning by value before C++17 can throw.
struct throwing_move {
  throwing_move() noexcept {}
  throwing_move(throwing_move const&) noexcept {}
  throwing_move(throwing_move&&) noexcept(false) {}
};

struct returns_lvalue {
  throwing_move const& query(cats::identity_element_t<throwing_move>) const noexcept
  {
    static throwing_move const e;
    return e;
  }
};

struct throwing_default_constructor {
  throwing_default_constructor() {}
  unsigned query(cats::identity_element_t<unsigned>) const noexcept { return 0; }
  unsigned query(cats::inverse_t, unsigned x) const noexcept { return x; }
};

}  // namespace

namespace yk {
namespace cats {

template<>
struct operation_laws<concatenation, int, instances::strict> : std::integral_constant<law_set, structures::monoid> {};

template<>
struct operation_laws<max_op, unsigned, instances::strict> : std::integral_constant<law_set, structures::semilattice> {};

// strengthens the declaration of strict
template<>
struct operation_laws<max_op, unsigned, extended> : std::integral_constant<law_set, structures::bounded_semilattice | laws::selective> {};

template<>
struct identity_element_traits<queried, unsigned> {
  static constexpr unsigned identity_element(queried const&) noexcept { return 2; }
};

template<>
struct inverse_traits<queried, unsigned> {
  static constexpr unsigned inverse(queried const&, unsigned x) noexcept { return x + 2; }
};

template<>
struct identity_element_traits<throwing_traits, unsigned> {
  static unsigned identity_element(throwing_traits const&) { return 0; }
};

template<>
struct inverse_traits<throwing_traits, unsigned> {
  static unsigned inverse(throwing_traits const&, unsigned x) { return x; }
};

}  // namespace cats
}  // namespace yk

TEST_CASE("strict declares exact laws only")
{
  STATIC_REQUIRE(laws_of<std::plus<unsigned>, unsigned, instances::strict>() == structures::commutative_group);
  STATIC_REQUIRE(laws_of<std::multiplies<unsigned long long>, unsigned long long, instances::strict>() == structures::commutative_monoid);
  STATIC_REQUIRE(laws_of<std::bit_and<unsigned long>, unsigned long, instances::strict>() == structures::bounded_semilattice);
  STATIC_REQUIRE(laws_of<std::bit_or<unsigned>, unsigned, instances::strict>() == structures::bounded_semilattice);
  STATIC_REQUIRE(laws_of<std::bit_xor<unsigned>, unsigned, instances::strict>() == structures::commutative_group);
  STATIC_REQUIRE(laws_of<std::bit_and<bool>, bool, instances::strict>() == structures::bounded_semilattice);
  STATIC_REQUIRE(laws_of<std::bit_xor<bool>, bool, instances::strict>() == structures::commutative_group);

  // signed overflow is undefined
  STATIC_REQUIRE(!declares<std::plus<int>, int, instances::strict>::value);
  // floating-point addition is not associative
  STATIC_REQUIRE(!declares<std::plus<double>, double, instances::strict>::value);
  // unsigned short is promoted to int, whose multiplication can overflow
  STATIC_REQUIRE(!declares<std::multiplies<unsigned short>, unsigned short, instances::strict>::value);
  STATIC_REQUIRE(!declares<std::bit_and<int>, int, instances::strict>::value);
  STATIC_REQUIRE(!declares<std::plus<bool>, bool, instances::strict>::value);
}

TEST_CASE("lenient adds signed and floating-point arithmetic")
{
  STATIC_REQUIRE(laws_of<std::plus<int>, int, instances::lenient>() == structures::commutative_group);
  STATIC_REQUIRE(laws_of<std::multiplies<double>, double, instances::lenient>() == structures::commutative_monoid);
  STATIC_REQUIRE(laws_of<std::plus<unsigned short>, unsigned short, instances::lenient>() == structures::commutative_group);
  STATIC_REQUIRE(laws_of<std::bit_and<int>, int, instances::lenient>() == structures::bounded_semilattice);

  // falls back to strict
  STATIC_REQUIRE(laws_of<std::plus<unsigned>, unsigned, instances::lenient>() == structures::commutative_group);
  STATIC_REQUIRE(laws_of<std::bit_or<bool>, bool, instances::lenient>() == structures::bounded_semilattice);

  STATIC_REQUIRE(!declares<std::plus<bool>, bool, instances::lenient>::value);
  STATIC_REQUIRE(!declares<std::minus<int>, int, instances::lenient>::value);
}

TEST_CASE("the operation and the carrier must agree")
{
  STATIC_REQUIRE(!declares<std::plus<int>, long, instances::lenient>::value);
  STATIC_REQUIRE(!declares<std::plus<unsigned>, int, instances::lenient>::value);
}

TEST_CASE("user declarations and user instance sets")
{
  STATIC_REQUIRE(laws_of<concatenation, int, instances::strict>() == structures::monoid);
  STATIC_REQUIRE(laws_of<concatenation, int, instances::lenient>() == structures::monoid);
  STATIC_REQUIRE(laws_of<concatenation, int, extended>() == structures::monoid);
  STATIC_REQUIRE(!declares<concatenation, long, instances::strict>::value);

  STATIC_REQUIRE(laws_of<max_op, unsigned, instances::lenient>() == structures::semilattice);
  STATIC_REQUIRE(laws_of<max_op, unsigned, extended>() == (structures::bounded_semilattice | yk::cats::laws::selective));
  STATIC_REQUIRE(laws_of<std::plus<int>, int, extended>() == structures::commutative_group);
}

TEST_CASE("operation_structure_tag dispatches on the declared laws")
{
  STATIC_REQUIRE(std::is_same<cats::operation_structure_tag<std::plus<unsigned>, unsigned>, cats::structure_tag<structures::commutative_group>>::value);
  STATIC_REQUIRE(
      std::is_same<cats::operation_structure_tag<std::plus<int>, int, instances::lenient>, cats::structure_tag<structures::commutative_group>>::value
  );
}

TEST_CASE("satisfies tells whether the declared laws include a structure")
{
  STATIC_REQUIRE(cats::satisfies<std::plus<unsigned>, unsigned, structures::monoid>::value);
  STATIC_REQUIRE(cats::satisfies<std::plus<unsigned>, unsigned, structures::commutative_group>::value);
  STATIC_REQUIRE(!cats::satisfies<std::multiplies<unsigned>, unsigned, structures::group>::value);
  STATIC_REQUIRE(cats::satisfies<std::plus<int>, int, structures::group>::value);

  STATIC_REQUIRE(cats::satisfies<max_op, unsigned, structures::semilattice, instances::strict>::value);
  STATIC_REQUIRE(!cats::satisfies<max_op, unsigned, structures::monoid, instances::strict>::value);
  STATIC_REQUIRE(cats::satisfies<max_op, unsigned, structures::bounded_semilattice | yk::cats::laws::selective, extended>::value);
}

TEST_CASE("satisfies is false when no laws are declared")
{
  STATIC_REQUIRE(!cats::satisfies<std::minus<unsigned>, unsigned, structures::magma>::value);
  STATIC_REQUIRE(!cats::satisfies<std::plus<int>, int, structures::magma, instances::strict>::value);
  STATIC_REQUIRE(!cats::satisfies<std::plus<int>, long, structures::magma>::value);
}

TEST_CASE("identity elements and inverses of the standard operations")
{
  STATIC_REQUIRE(cats::identity_element<unsigned>(std::plus<unsigned>{}) == 0u);
  STATIC_REQUIRE(cats::identity_element<int>(std::multiplies<int>{}) == 1);
  STATIC_REQUIRE(cats::identity_element<unsigned>(std::bit_and<unsigned>{}) == UINT_MAX);
  STATIC_REQUIRE(cats::identity_element<unsigned>(std::bit_or<unsigned>{}) == 0u);
  STATIC_REQUIRE(cats::identity_element<bool>(std::bit_and<bool>{}));
  STATIC_REQUIRE(!cats::identity_element<bool>(std::bit_xor<bool>{}));

  STATIC_REQUIRE(cats::inverse(std::plus<unsigned>{}, 1u) == UINT_MAX);
  STATIC_REQUIRE(cats::inverse(std::plus<int>{}, 3) == -3);
  STATIC_REQUIRE(cats::inverse(std::bit_xor<unsigned>{}, 5u) == 5u);
}

TEST_CASE("member queries take precedence over the traits")
{
  STATIC_REQUIRE(cats::identity_element<unsigned>(queried{}) == 1u);
  STATIC_REQUIRE(cats::inverse(queried{}, 3u) == 4u);

  STATIC_REQUIRE(cats::identity_element<unsigned>(generic_query{}) == 7u);
  STATIC_REQUIRE(cats::identity_element<long>(generic_query{}) == 7l);
}

TEST_CASE("stateless overloads of identity_element and inverse")
{
  STATIC_REQUIRE(cats::identity_element<unsigned, std::plus<unsigned>>() == 0u);
  STATIC_REQUIRE(cats::identity_element<unsigned, std::bit_and<unsigned>>() == UINT_MAX);
  STATIC_REQUIRE(cats::inverse<std::plus<unsigned>>(1u) == UINT_MAX);

  // a default-constructed operation still answers member queries
  STATIC_REQUIRE(cats::identity_element<unsigned, queried>() == 1u);
  STATIC_REQUIRE(cats::inverse<queried>(3u) == 4u);
}

TEST_CASE("identity_element and inverse are noexcept exactly when what they dispatch to is")
{
  STATIC_REQUIRE(noexcept(cats::identity_element<unsigned>(std::plus<unsigned>{})));
  STATIC_REQUIRE(noexcept(cats::inverse(std::plus<unsigned>{}, 1u)));
  STATIC_REQUIRE(noexcept(cats::identity_element<unsigned>(queried{})));
  STATIC_REQUIRE(noexcept(cats::inverse(queried{}, 1u)));

  STATIC_REQUIRE(!noexcept(cats::identity_element<unsigned>(throwing_queried{})));
  STATIC_REQUIRE(!noexcept(cats::inverse(throwing_queried{}, 1u)));
  STATIC_REQUIRE(!noexcept(cats::identity_element<unsigned>(throwing_traits{})));
  STATIC_REQUIRE(!noexcept(cats::inverse(throwing_traits{}, 1u)));
  STATIC_REQUIRE(!noexcept(cats::identity_element<unsigned>(converting_query{})));
  STATIC_REQUIRE(!noexcept(cats::inverse(converting_query{}, 1u)));
  STATIC_REQUIRE(!noexcept(cats::identity_element<explicitly_constructible>(explicit_constructor_query{})));
  STATIC_REQUIRE(!noexcept(cats::inverse(explicit_constructor_query{}, explicitly_constructible())));

#if defined(__cpp_guaranteed_copy_elision) && __cpp_guaranteed_copy_elision >= 201606L
  STATIC_REQUIRE(noexcept(cats::identity_element<throwing_move>(returns_lvalue{})));
#else
  STATIC_REQUIRE(!noexcept(cats::identity_element<throwing_move>(returns_lvalue{})));
#endif
}

TEST_CASE("stateless overloads are noexcept exactly when constructing the operation and the call are")
{
  STATIC_REQUIRE(noexcept(cats::identity_element<unsigned, std::plus<unsigned>>()));
  STATIC_REQUIRE(noexcept(cats::inverse<std::plus<unsigned>>(1u)));
  STATIC_REQUIRE(noexcept(cats::identity_element<unsigned, queried>()));
  STATIC_REQUIRE(noexcept(cats::inverse<queried>(1u)));

  STATIC_REQUIRE(!noexcept(cats::identity_element<unsigned, throwing_queried>()));
  STATIC_REQUIRE(!noexcept(cats::identity_element<unsigned, throwing_default_constructor>()));
  STATIC_REQUIRE(!noexcept(cats::inverse<throwing_default_constructor>(1u)));
}

TEST_CASE("is_nothrow_identity_element and is_nothrow_inverse")
{
  STATIC_REQUIRE(cats::is_nothrow_identity_element<std::plus<unsigned>, unsigned>::value);
  STATIC_REQUIRE(cats::is_nothrow_inverse<std::plus<unsigned>, unsigned>::value);
  STATIC_REQUIRE(cats::is_nothrow_identity_element<queried, unsigned>::value);
  STATIC_REQUIRE(cats::is_nothrow_inverse<queried, unsigned>::value);

  STATIC_REQUIRE(!cats::is_nothrow_identity_element<throwing_queried, unsigned>::value);
  STATIC_REQUIRE(!cats::is_nothrow_inverse<throwing_queried, unsigned>::value);
  STATIC_REQUIRE(!cats::is_nothrow_identity_element<explicit_constructor_query, explicitly_constructible>::value);

  // false rather than ill-formed when nothing is declared
  STATIC_REQUIRE(!cats::is_nothrow_identity_element<std::minus<unsigned>, unsigned>::value);
  STATIC_REQUIRE(!cats::is_nothrow_inverse<std::multiplies<unsigned>, unsigned>::value);
}
