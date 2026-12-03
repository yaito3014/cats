#include <yk/cats.hpp>
#include <yk/cats/law_checks.hpp>

#include <functional>
#include <vector>

namespace cats = yk::cats;

namespace {

// commutative, but not associative
struct midpoint {
  unsigned operator()(unsigned a, unsigned b) const { return a / 2 + b / 2 + (a % 2 + b % 2) / 2; }
};

// a group, but neither its identity element nor its inverses are declared
struct add {
  unsigned operator()(unsigned a, unsigned b) const { return a + b; }
};

// a group whose operation cannot be default-constructed
struct offset_add {
  unsigned offset;
  explicit offset_add(unsigned o) : offset(o) {}
  unsigned operator()(unsigned a, unsigned b) const { return a + b - offset; }
};

// a semilattice without an identity element
struct maximum {
  unsigned operator()(unsigned a, unsigned b) const { return a < b ? b : a; }
};

struct weakened {
  using fallback = cats::instances::strict;
};

}  // namespace

namespace yk {
namespace cats {

#if defined(YK_CATS_TEST_NOT_ASSOCIATIVE)
template<>
struct operation_laws<midpoint, unsigned, instances::strict> : std::integral_constant<law_set, structures::commutative_magma> {};
#elif defined(YK_CATS_TEST_WEAKENED_FALLBACK) || defined(YK_CATS_TEST_SATISFIES_WEAKENED_FALLBACK)
template<>
struct operation_laws<std::plus<unsigned>, unsigned, weakened> : std::integral_constant<law_set, structures::commutative_monoid> {};
#elif defined(YK_CATS_TEST_NOT_DEFAULT_CONSTRUCTIBLE)
template<>
struct operation_laws<offset_add, unsigned, instances::strict> : std::integral_constant<law_set, structures::commutative_semigroup> {};
#elif defined(YK_CATS_TEST_FOLD_WITHOUT_MONOID)
template<>
struct operation_laws<maximum, unsigned, instances::strict> : std::integral_constant<law_set, structures::semilattice> {};
#endif

}  // namespace cats
}  // namespace yk

#if defined(YK_CATS_TEST_UNDECLARED_OPERATION)
cats::operation_structure_tag<std::minus<unsigned>, unsigned> const tag = nullptr;
#elif defined(YK_CATS_TEST_STRICT_SIGNED)
cats::operation_structure_tag<std::plus<int>, int, cats::instances::strict> const tag = nullptr;
#elif defined(YK_CATS_TEST_WEAKENED_FALLBACK)
cats::operation_structure_tag<std::plus<unsigned>, unsigned, weakened> const tag = nullptr;
#elif defined(YK_CATS_TEST_SATISFIES_WEAKENED_FALLBACK)
bool const result = cats::satisfies<std::plus<unsigned>, unsigned, cats::structures::monoid, weakened>::value;
#elif defined(YK_CATS_TEST_MISSING_IDENTITY_ELEMENT)
unsigned const result = cats::identity_element<unsigned>(add{});
#elif defined(YK_CATS_TEST_MISSING_INVERSE)
unsigned const result = cats::inverse(add{}, 1u);
#elif defined(YK_CATS_TEST_NOT_ASSOCIATIVE)
unsigned const result = cats::power(midpoint{}, 1u, 2);
#elif defined(YK_CATS_TEST_NOT_DEFAULT_CONSTRUCTIBLE)
unsigned const result = cats::power<offset_add>(1u, 2);
#elif defined(YK_CATS_TEST_NON_INTEGER_EXPONENT)
unsigned const result = cats::power(std::plus<unsigned>{}, 1u, 2.0);
#elif defined(YK_CATS_TEST_FOLD_WITHOUT_MONOID)
unsigned const result = cats::fold<maximum, cats::instances::strict>(std::vector<unsigned>{1u});
#elif defined(YK_CATS_TEST_UNDECLARED_LAWS_HOLD)
bool const result = cats::law_checks::operation_declared_laws_hold(std::minus<unsigned>{}, 1u);
#endif
