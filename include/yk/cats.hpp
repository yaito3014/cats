#ifndef YK_ZZ_CATS_HPP
#define YK_ZZ_CATS_HPP

#include <functional>
#include <memory>
#include <type_traits>
#include <utility>
#include <vector>

#if __cplusplus >= 201703L || (defined(_MSVC_LANG) && _MSVC_LANG >= 201703L)
#  include <optional>
#endif

#include <cassert>
#include <climits>
#include <cstddef>
#include <cstdint>

// A const variable at namespace scope has internal linkage unless it is
// inline, and a module cannot export a name with internal linkage.
#if __cpp_inline_variables >= 201606L
#  define YK_CATS_INLINE inline
#else
#  define YK_CATS_INLINE
#endif

namespace yk {

namespace cats {

using law_set = std::uint_least32_t;

namespace detail {

template<class T, T... Is>
struct integer_sequence {
  using value_type = T;
  static constexpr std::size_t size() noexcept { return sizeof...(Is); }
};

template<class T, std::size_t N, T... Is>
struct make_integer_sequence_impl : make_integer_sequence_impl<T, N - 1, T(N - 1), Is...> {};

template<class T, T... Is>
struct make_integer_sequence_impl<T, 0, Is...> {
  using type = integer_sequence<T, Is...>;
};

template<class IntegerType, IntegerType Count>
using make_integer_sequence = typename make_integer_sequence_impl<IntegerType, Count>::type;

template<
    class BitmaskIntegralConstant,
    class IndexIntegralSequence = make_integer_sequence<unsigned, sizeof(typename BitmaskIntegralConstant::value_type) * CHAR_BIT>,
    class IntermediateIntegralSequence = integer_sequence<typename BitmaskIntegralConstant::value_type>>
struct decompose {};

template<class BitmaskType, BitmaskType Bitmask, unsigned Head, unsigned... Rest, BitmaskType... Intermediates>
struct decompose<std::integral_constant<BitmaskType, Bitmask>, integer_sequence<unsigned, Head, Rest...>, integer_sequence<BitmaskType, Intermediates...>> {
  using type = typename std::conditional<
      ((Bitmask >> Head) & 1) != 0,
      decompose<
          std::integral_constant<BitmaskType, Bitmask & ~(BitmaskType{1} << Head)>, integer_sequence<unsigned, Rest...>,
          integer_sequence<BitmaskType, Intermediates..., (BitmaskType{1} << Head)>>,
      decompose<std::integral_constant<BitmaskType, Bitmask>, integer_sequence<unsigned, Rest...>, integer_sequence<BitmaskType, Intermediates...>>>::type::
      type;
};

template<class BitmaskType, BitmaskType Bitmask, BitmaskType... Bits>
struct decompose<std::integral_constant<BitmaskType, Bitmask>, integer_sequence<unsigned>, integer_sequence<BitmaskType, Bits...>> {
  using type = integer_sequence<BitmaskType, Bits...>;
};

template<law_set Laws>
struct law_lattice;

template<law_set Laws, class DecomposedIntegralSequence>
struct law_lattice_bases {};

template<law_set Laws, law_set... Bits>
struct law_lattice_bases<Laws, integer_sequence<law_set, Bits...>> : virtual law_lattice<Laws & ~Bits>... {};

// law_lattice<S> is a virtual base of law_lattice<L> iff S is a subset of L.
template<law_set Laws>
struct law_lattice : law_lattice_bases<Laws, typename decompose<std::integral_constant<law_set, Laws>>::type> {};

}  // namespace detail

namespace laws {

YK_CATS_INLINE constexpr law_set associative = law_set{1} << 0;
YK_CATS_INLINE constexpr law_set unital = law_set{1} << 1;
YK_CATS_INLINE constexpr law_set divisible = law_set{1} << 2;  // For every a and b, a * x = b and y * a = b have unique solutions x and y.
YK_CATS_INLINE constexpr law_set commutative = law_set{1} << 3;
YK_CATS_INLINE constexpr law_set idempotent = law_set{1} << 4;
YK_CATS_INLINE constexpr law_set selective = law_set{1} << 5;  // a * b is either a or b; implies idempotent.

}  // namespace laws

namespace detail {

YK_CATS_INLINE constexpr law_set known_laws = laws::associative | laws::unital | laws::divisible | laws::commutative | laws::idempotent | laws::selective;
YK_CATS_INLINE constexpr law_set associative_divisible = laws::associative | laws::divisible;

constexpr bool uses_only_known_laws(law_set set) noexcept { return (set & ~known_laws) == 0; }

constexpr bool selective_implies_idempotent(law_set set) noexcept { return (set & laws::selective) == 0 || (set & laws::idempotent) != 0; }

// A nonempty associative quasigroup has an identity element.
constexpr bool associative_divisible_implies_unital(law_set set) noexcept
{
  return (set & associative_divisible) != associative_divisible || (set & laws::unital) != 0;
}

}  // namespace detail

constexpr bool is_valid_law_set(law_set set) noexcept
{
  return detail::uses_only_known_laws(set) && detail::selective_implies_idempotent(set) && detail::associative_divisible_implies_unital(set);
}

namespace detail {

template<law_set Laws>
struct checked_structure_tag {
  static_assert(uses_only_known_laws(Laws), "law_set uses a reserved bit");
  static_assert(selective_implies_idempotent(Laws), "selective implies idempotent");
  static_assert(associative_divisible_implies_unital(Laws), "associative and divisible imply unital");
  using type = law_lattice<Laws> const*;
};

}  // namespace detail

// A pointer rather than the class itself, so tags are trivially copyable and
// usable in constant expressions despite the virtual bases.
//
// Checking the law set here makes Laws non-deducible from structure_tag<Laws>.
// That is deliberate: a deducing overload would match every tag exactly and so
// outrank every concrete one. Use structure_tag<structures::magma> as the
// fallback overload instead.
template<law_set Laws>
using structure_tag = typename detail::checked_structure_tag<Laws>::type;

template<law_set Laws>
constexpr structure_tag<Laws> make_structure_tag() noexcept
{
  return nullptr;
}

namespace structures {

YK_CATS_INLINE constexpr law_set magma = law_set{0};

// clang-format off
YK_CATS_INLINE constexpr law_set commutative_magma      = magma                                                      | laws::commutative                    ;
YK_CATS_INLINE constexpr law_set unital_magma           = magma                     | laws::unital                                                          ;
YK_CATS_INLINE constexpr law_set semigroup              = magma | laws::associative                                                                         ;
YK_CATS_INLINE constexpr law_set commutative_semigroup  = magma | laws::associative                                  | laws::commutative                    ;
YK_CATS_INLINE constexpr law_set band                   = magma | laws::associative                                                      | laws::idempotent ;
YK_CATS_INLINE constexpr law_set semilattice            = magma | laws::associative                                  | laws::commutative | laws::idempotent ;
YK_CATS_INLINE constexpr law_set monoid                 = magma | laws::associative | laws::unital                                                          ;
YK_CATS_INLINE constexpr law_set commutative_monoid     = magma | laws::associative | laws::unital                   | laws::commutative                    ;
YK_CATS_INLINE constexpr law_set idempotent_monoid      = magma | laws::associative | laws::unital                                       | laws::idempotent ;
YK_CATS_INLINE constexpr law_set bounded_semilattice    = magma | laws::associative | laws::unital                   | laws::commutative | laws::idempotent ;
YK_CATS_INLINE constexpr law_set quasigroup             = magma                                    | laws::divisible                                        ;
YK_CATS_INLINE constexpr law_set commutative_quasigroup = magma                                    | laws::divisible | laws::commutative                    ;
YK_CATS_INLINE constexpr law_set idempotent_quasigroup  = magma                                    | laws::divisible                     | laws::idempotent ;
YK_CATS_INLINE constexpr law_set loop                   = magma                     | laws::unital | laws::divisible                                        ;
YK_CATS_INLINE constexpr law_set commutative_loop       = magma                     | laws::unital | laws::divisible | laws::commutative                    ;
YK_CATS_INLINE constexpr law_set group                  = magma | laws::associative | laws::unital | laws::divisible                                        ;
YK_CATS_INLINE constexpr law_set commutative_group      = magma | laws::associative | laws::unital | laws::divisible | laws::commutative                    ;
// clang-format on

}  // namespace structures

namespace instances {

// Laws that hold exactly, such as those of unsigned arithmetic.
struct strict {};

// Also laws that hold only up to overflow or rounding.
struct lenient {
  using fallback = strict;
};

}  // namespace instances

// Specializations derive from std::integral_constant<law_set, Laws>; the primary template covers the standard operations, then Instances::fallback.
template<class Op, class T, class Instances>
struct operation_laws;

namespace detail {

template<class T>
struct make_void {
  using type = void;
};

template<class Laws, class = void>
struct declares_laws : std::false_type {};

template<class Laws>
struct declares_laws<Laws, typename make_void<decltype(Laws::value)>::type> : std::true_type {};

enum class builtin_operation { none, plus, multiplies, bit_and, bit_or, bit_xor };

template<class Op>
struct builtin_operation_of : std::integral_constant<builtin_operation, builtin_operation::none> {};

template<class U>
struct builtin_operation_of<std::plus<U>> : std::integral_constant<builtin_operation, builtin_operation::plus> {
  using operand_type = U;
};

template<class U>
struct builtin_operation_of<std::multiplies<U>> : std::integral_constant<builtin_operation, builtin_operation::multiplies> {
  using operand_type = U;
};

template<class U>
struct builtin_operation_of<std::bit_and<U>> : std::integral_constant<builtin_operation, builtin_operation::bit_and> {
  using operand_type = U;
};

template<class U>
struct builtin_operation_of<std::bit_or<U>> : std::integral_constant<builtin_operation, builtin_operation::bit_or> {
  using operand_type = U;
};

template<class U>
struct builtin_operation_of<std::bit_xor<U>> : std::integral_constant<builtin_operation, builtin_operation::bit_xor> {
  using operand_type = U;
};

// Integral promotion leaves T unchanged, so a transparent operator applied to
// two Ts yields a T and unsigned arithmetic on T is performed modulo 2^N.
template<class T, bool = std::is_arithmetic<T>::value>
struct is_unpromoted_arithmetic : std::false_type {};

template<class T>
struct is_unpromoted_arithmetic<T, true> : std::is_same<decltype(+std::declval<T>()), T> {};

template<class Op, class T, class Operand = typename builtin_operation_of<Op>::operand_type>
struct is_closed_builtin_operation : std::is_same<Operand, T> {};

template<class Op, class T>
struct is_closed_builtin_operation<Op, T, void> : is_unpromoted_arithmetic<T> {};

template<class Op, class T, bool = builtin_operation_of<Op>::value != builtin_operation::none>
struct builtin_operation_on : std::integral_constant<builtin_operation, builtin_operation::none> {};

template<class Op, class T>
struct builtin_operation_on<Op, T, true>
    : std::integral_constant<builtin_operation, is_closed_builtin_operation<Op, T>::value ? builtin_operation_of<Op>::value : builtin_operation::none> {};

constexpr bool is_bitwise(builtin_operation op) noexcept
{
  return op == builtin_operation::bit_and || op == builtin_operation::bit_or || op == builtin_operation::bit_xor;
}

template<class T>
constexpr bool has_exact_builtin_laws(builtin_operation op) noexcept
{
  return op != builtin_operation::none
         && ((std::is_integral<T>::value && std::is_unsigned<T>::value && is_unpromoted_arithmetic<T>::value)
             || (is_bitwise(op) && std::is_same<T, bool>::value));
}

template<class T>
constexpr bool has_builtin_laws(builtin_operation op) noexcept
{
  return op != builtin_operation::none && (is_bitwise(op) ? std::is_integral<T>::value : std::is_arithmetic<T>::value && !std::is_same<T, bool>::value);
}

YK_CATS_INLINE constexpr law_set builtin_laws(builtin_operation op) noexcept
{
  return op == builtin_operation::plus || op == builtin_operation::bit_xor ? structures::commutative_group
         : op == builtin_operation::multiplies                             ? structures::commutative_monoid
                                                                           : structures::bounded_semilattice;
}

template<class Op, class T, class Instances>
struct builtin_operation_laws {};

template<class Op, class T, bool = has_exact_builtin_laws<T>(builtin_operation_on<Op, T>::value)>
struct exact_builtin_operation_laws {};

template<class Op, class T>
struct exact_builtin_operation_laws<Op, T, true> : std::integral_constant<law_set, builtin_laws(builtin_operation_on<Op, T>::value)> {};

template<class Op, class T>
struct builtin_operation_laws<Op, T, instances::strict> : exact_builtin_operation_laws<Op, T> {};

template<class Op, class T, bool = !has_exact_builtin_laws<T>(builtin_operation_on<Op, T>::value) && has_builtin_laws<T>(builtin_operation_on<Op, T>::value)>
struct inexact_builtin_operation_laws {};

template<class Op, class T>
struct inexact_builtin_operation_laws<Op, T, true> : std::integral_constant<law_set, builtin_laws(builtin_operation_on<Op, T>::value)> {};

template<class Op, class T>
struct builtin_operation_laws<Op, T, instances::lenient> : inexact_builtin_operation_laws<Op, T> {};

template<class Op, class T, class Instances, class = void>
struct fallback_operation_laws {};

template<class Op, class T, class Instances>
struct fallback_operation_laws<Op, T, Instances, typename make_void<typename Instances::fallback>::type> : operation_laws<Op, T, typename Instances::fallback> {
};

template<class Op, class T, class Instances>
struct default_operation_laws : std::conditional<
                                    declares_laws<builtin_operation_laws<Op, T, Instances>>::value, builtin_operation_laws<Op, T, Instances>,
                                    fallback_operation_laws<Op, T, Instances>>::type {};

}  // namespace detail

template<class Op, class T, class Instances>
struct operation_laws : detail::default_operation_laws<Op, T, Instances> {};

namespace detail {

template<class Laws, bool = declares_laws<Laws>::value>
struct declared_laws : std::integral_constant<law_set, structures::magma> {};

template<class Laws>
struct declared_laws<Laws, true> : std::integral_constant<law_set, Laws::value> {};

template<class Op, class T, class Instances, class = void>
struct strengthens_fallbacks : std::true_type {};

template<class Op, class T, class Instances>
struct strengthens_fallbacks<Op, T, Instances, typename make_void<typename Instances::fallback>::type>
    : std::integral_constant<
          bool,
          (!declares_laws<operation_laws<Op, T, typename Instances::fallback>>::value
           || (declares_laws<operation_laws<Op, T, Instances>>::value
               && (declared_laws<operation_laws<Op, T, typename Instances::fallback>>::value & ~declared_laws<operation_laws<Op, T, Instances>>::value) == 0))
              && strengthens_fallbacks<Op, T, typename Instances::fallback>::value> {};

template<class Op, class T, class Instances>
struct checked_operation_laws {
  static_assert(declares_laws<operation_laws<Op, T, Instances>>::value, "no laws are declared for the operation on the carrier");
  static_assert(strengthens_fallbacks<Op, T, Instances>::value, "an instance set must not weaken the laws of its fallback");
  static constexpr law_set value = declared_laws<operation_laws<Op, T, Instances>>::value;
};

}  // namespace detail

template<class Op, class T, class Instances = instances::lenient>
using operation_structure_tag = structure_tag<detail::checked_operation_laws<Op, T, Instances>::value>;

namespace detail {

template<class Op, class T, law_set Laws, class Instances, bool = declares_laws<operation_laws<Op, T, Instances>>::value>
struct satisfies_impl : std::false_type {};

template<class Op, class T, law_set Laws, class Instances>
struct satisfies_impl<Op, T, Laws, Instances, true> : std::integral_constant<bool, (checked_operation_laws<Op, T, Instances>::value & Laws) == Laws> {};

}  // namespace detail

// False rather than ill-formed when no laws are declared, so it can select specializations and overloads.
template<class Op, class T, law_set Laws, class Instances = instances::lenient>
struct satisfies : detail::satisfies_impl<Op, T, Laws, Instances> {
  static_assert(detail::uses_only_known_laws(Laws), "law_set uses a reserved bit");
};

// Keys for op.query(...), which takes precedence over the traits below.
template<class T>
struct identity_element_t {};

struct inverse_t {};

// Specializations provide static constexpr T identity_element(Op const&).
template<class Op, class T>
struct identity_element_traits;

// Specializations provide static constexpr T inverse(Op const&, T const&).
template<class Op, class T>
struct inverse_traits;

namespace detail {

template<builtin_operation Op, class T>
struct builtin_identity_element {};

template<class T>
struct builtin_identity_element<builtin_operation::plus, T> {
  template<class Op>
  static constexpr T identity_element(Op const&) noexcept
  {
    return T(0);
  }
};

template<class T>
struct builtin_identity_element<builtin_operation::multiplies, T> {
  template<class Op>
  static constexpr T identity_element(Op const&) noexcept
  {
    return T(1);
  }
};

template<class T>
struct builtin_identity_element<builtin_operation::bit_and, T> {
  template<class Op>
  static constexpr T identity_element(Op const&) noexcept
  {
    return static_cast<T>(-1);
  }
};

template<class T>
struct builtin_identity_element<builtin_operation::bit_or, T> {
  template<class Op>
  static constexpr T identity_element(Op const&) noexcept
  {
    return T(0);
  }
};

template<class T>
struct builtin_identity_element<builtin_operation::bit_xor, T> {
  template<class Op>
  static constexpr T identity_element(Op const&) noexcept
  {
    return T(0);
  }
};

template<builtin_operation Op, class T>
struct builtin_inverse {};

template<class T>
struct builtin_inverse<builtin_operation::plus, T> {
  template<class Op>
  static constexpr T inverse(Op const&, T const& x) noexcept
  {
    return static_cast<T>(-x);
  }
};

template<class T>
struct builtin_inverse<builtin_operation::bit_xor, T> {
  template<class Op>
  static constexpr T inverse(Op const&, T const& x) noexcept
  {
    return x;
  }
};

template<class Op, class T>
struct builtin_operation_with_laws
    : std::integral_constant<
          builtin_operation, has_builtin_laws<T>(builtin_operation_on<Op, T>::value) ? builtin_operation_on<Op, T>::value : builtin_operation::none> {};

template<class Op, class T, class = void>
struct has_identity_element_query : std::false_type {};

template<class Op, class T>
struct has_identity_element_query<Op, T, typename make_void<decltype(std::declval<Op const&>().query(identity_element_t<T>()))>::type> : std::true_type {};

template<class Op, class T, class = void>
struct has_identity_element_traits : std::false_type {};

template<class Op, class T>
struct has_identity_element_traits<Op, T, typename make_void<decltype(identity_element_traits<Op, T>::identity_element(std::declval<Op const&>()))>::type>
    : std::true_type {};

template<class Op, class T, class = void>
struct has_inverse_query : std::false_type {};

template<class Op, class T>
struct has_inverse_query<Op, T, typename make_void<decltype(std::declval<Op const&>().query(inverse_t(), std::declval<T const&>()))>::type> : std::true_type {};

template<class Op, class T, class = void>
struct has_inverse_traits : std::false_type {};

template<class Op, class T>
struct has_inverse_traits<Op, T, typename make_void<decltype(inverse_traits<Op, T>::inverse(std::declval<Op const&>(), std::declval<T const&>()))>::type>
    : std::true_type {};

}  // namespace detail

template<class Op, class T>
struct identity_element_traits : detail::builtin_identity_element<detail::builtin_operation_with_laws<Op, T>::value, T> {};

template<class Op, class T>
struct inverse_traits : detail::builtin_inverse<detail::builtin_operation_with_laws<Op, T>::value, T> {};

namespace detail {

// Declared only: noexcept(detail::copy_initialize<T>(e)) tells whether copy-initializing a T from e can throw.
// It takes e itself rather than its type: from C++17, a prvalue of type T initializes the parameter without a move.
template<class T>
void copy_initialize(T) noexcept;

// Before C++17, returning a prvalue may move it.
#if defined(__cpp_guaranteed_copy_elision) && __cpp_guaranteed_copy_elision >= 201606L
template<class T>
struct is_nothrow_returnable : std::true_type {};
#else
template<class T>
struct is_nothrow_returnable : std::is_nothrow_move_constructible<T> {};
#endif

// MSVC 14.44 and 14.5x crash compiling a module that exports a class template
// whose base-specifier's template argument is noexcept(f<T>(op.query(...)));
// holding the expression in a static member avoids that.
template<class Op, class T>
struct is_nothrow_identity_element_query {
  static constexpr bool value = noexcept(detail::copy_initialize<T>(std::declval<Op const&>().query(identity_element_t<T>())));
};

template<class Op, class T>
struct is_nothrow_inverse_query {
  static constexpr bool value = noexcept(detail::copy_initialize<T>(std::declval<Op const&>().query(inverse_t(), std::declval<T const&>())));
};

// False when nothing is declared, so that identity_element reports that instead of failing here.
template<class Op, class T, bool = has_identity_element_query<Op, T>::value, bool = has_identity_element_traits<Op, T>::value>
struct is_nothrow_identity_element_impl : std::false_type {};

template<class Op, class T, bool HasTraits>
struct is_nothrow_identity_element_impl<Op, T, true, HasTraits>
    : std::integral_constant<bool, is_nothrow_identity_element_query<Op, T>::value && is_nothrow_returnable<T>::value> {};

template<class Op, class T>
struct is_nothrow_identity_element_impl<Op, T, false, true>
    : std::integral_constant<
          bool, noexcept(detail::copy_initialize<T>(identity_element_traits<Op, T>::identity_element(std::declval<Op const&>())))
                    && is_nothrow_returnable<T>::value> {};

template<class Op, class T, bool = has_inverse_query<Op, T>::value, bool = has_inverse_traits<Op, T>::value>
struct is_nothrow_inverse_impl : std::false_type {};

template<class Op, class T, bool HasTraits>
struct is_nothrow_inverse_impl<Op, T, true, HasTraits>
    : std::integral_constant<bool, is_nothrow_inverse_query<Op, T>::value && is_nothrow_returnable<T>::value> {};

template<class Op, class T>
struct is_nothrow_inverse_impl<Op, T, false, true>
    : std::integral_constant<
          bool, noexcept(detail::copy_initialize<T>(inverse_traits<Op, T>::inverse(std::declval<Op const&>(), std::declval<T const&>())))
                    && is_nothrow_returnable<T>::value> {};

template<class Op, class T, bool = has_identity_element_query<Op, T>::value>
struct identity_element_dispatch {
  static constexpr T identity_element(Op const& op) noexcept(is_nothrow_identity_element_impl<Op, T>::value) { return op.query(identity_element_t<T>()); }
};

template<class Op, class T>
struct identity_element_dispatch<Op, T, false> {
  static constexpr T identity_element(Op const& op) noexcept(is_nothrow_identity_element_impl<Op, T>::value)
  {
    return identity_element_traits<Op, T>::identity_element(op);
  }
};

template<class Op, class T, bool = has_inverse_query<Op, T>::value>
struct inverse_dispatch {
  static constexpr T inverse(Op const& op, T const& x) noexcept(is_nothrow_inverse_impl<Op, T>::value) { return op.query(inverse_t(), x); }
};

template<class Op, class T>
struct inverse_dispatch<Op, T, false> {
  static constexpr T inverse(Op const& op, T const& x) noexcept(is_nothrow_inverse_impl<Op, T>::value) { return inverse_traits<Op, T>::inverse(op, x); }
};

template<class Op>
constexpr Op make_stateless_operation() noexcept(std::is_nothrow_default_constructible<Op>::value && is_nothrow_returnable<Op>::value)
{
  static_assert(std::is_default_constructible<Op>::value, "an overload without an operation parameter requires a default-constructible operation");
  return Op();
}

}  // namespace detail

// True when identity_element<T>(op) is declared for an op of type Op const& and cannot throw.
template<class Op, class T>
struct is_nothrow_identity_element : detail::is_nothrow_identity_element_impl<Op, T> {};

// True when inverse(op, x) is declared for an op of type Op const& and an x of type T const& and cannot throw.
template<class Op, class T>
struct is_nothrow_inverse : detail::is_nothrow_inverse_impl<Op, T> {};

template<class T, class Op>
constexpr T identity_element(Op const& op) noexcept(is_nothrow_identity_element<Op, T>::value)
{
  static_assert(
      detail::has_identity_element_query<Op, T>::value || detail::has_identity_element_traits<Op, T>::value,
      "no identity element is declared for the operation on the carrier"
  );
  return detail::identity_element_dispatch<Op, T>::identity_element(op);
}

template<class T, class Op>
constexpr T identity_element() noexcept(noexcept(identity_element<T>(detail::make_stateless_operation<Op>())))
{
  return identity_element<T>(detail::make_stateless_operation<Op>());
}

template<class Op, class T>
constexpr T inverse(Op const& op, T const& x) noexcept(is_nothrow_inverse<Op, T>::value)
{
  static_assert(detail::has_inverse_query<Op, T>::value || detail::has_inverse_traits<Op, T>::value, "no inverse is declared for the operation on the carrier");
  return detail::inverse_dispatch<Op, T>::inverse(op, x);
}

template<class Op, class T>
constexpr T inverse(T const& x) noexcept(noexcept(inverse(detail::make_stateless_operation<Op>(), x)))
{
  return inverse(detail::make_stateless_operation<Op>(), x);
}

namespace detail {

template<class Integer>
constexpr bool is_negative(Integer n) noexcept
{
  return n < Integer(0);
}

// |n|, computed in the unsigned type so that it is exact for the minimum value.
template<class Integer>
constexpr typename std::make_unsigned<Integer>::type magnitude(Integer n) noexcept
{
  using unsigned_type = typename std::make_unsigned<Integer>::type;
  return is_negative(n) ? static_cast<unsigned_type>(unsigned_type(0) - static_cast<unsigned_type>(n)) : static_cast<unsigned_type>(n);
}

template<class Op, class T, class Unsigned>
constexpr T power_positive(Op const& op, T const& x, Unsigned n)
{
  return n == 1       ? x
         : n % 2 == 0 ? power_positive(op, T(op(x, x)), static_cast<Unsigned>(n / 2))
                      : T(op(x, power_positive(op, T(op(x, x)), static_cast<Unsigned>(n / 2))));
}

template<class Op, class T, class Integer>
constexpr T power_impl(structure_tag<structures::semigroup>, Op const& op, T const& x, Integer n)
{
  return assert(n >= 1), power_positive(op, x, magnitude(n));
}

template<class Op, class T, class Integer>
constexpr T power_impl(structure_tag<structures::monoid>, Op const& op, T const& x, Integer n)
{
  return assert(!is_negative(n)), n == 0 ? identity_element<T>(op) : power_positive(op, x, magnitude(n));
}

template<class Op, class T, class Integer>
constexpr T power_impl(structure_tag<structures::group>, Op const& op, T const& x, Integer n)
{
  return n == 0 ? identity_element<T>(op) : power_positive(op, is_negative(n) ? inverse(op, x) : x, magnitude(n));
}

template<class Op, class T, class Integer>
constexpr T power_impl(structure_tag<structures::band>, Op const&, T const& x, Integer n)
{
  return assert(n >= 1), x;
}

template<class Op, class T, class Integer>
constexpr T power_impl(structure_tag<structures::idempotent_monoid>, Op const& op, T const& x, Integer n)
{
  return assert(!is_negative(n)), n == 0 ? identity_element<T>(op) : x;
}

// Only a one-element carrier satisfies these laws, so every power is x.
template<class Op, class T, class Integer>
constexpr T power_impl(structure_tag<structures::group | laws::idempotent>, Op const&, T const& x, Integer)
{
  return x;
}

}  // namespace detail

// Requires n >= 1, n >= 0 if unital, or any n for a group.
template<class Instances = instances::lenient, class Op, class T, class Integer>
constexpr T power(Op const& op, T const& x, Integer n)
{
  static_assert(std::is_integral<Integer>::value && !std::is_same<Integer, bool>::value, "power requires an integer exponent");
  static_assert((detail::checked_operation_laws<Op, T, Instances>::value & laws::associative) != 0, "power requires an associative operation");
  return detail::power_impl(operation_structure_tag<Op, T, Instances>(), op, x, n);
}

template<class Op, class Instances = instances::lenient, class T, class Integer>
constexpr T power(T const& x, Integer n)
{
  return power<Instances>(detail::make_stateless_operation<Op>(), x, n);
}

// Specializations provide using value_type = A; and template<class B> using rebind = F<B>;
template<class FA>
struct type_constructor_traits {};

template<class FA>
using value_type_t = typename type_constructor_traits<FA>::value_type;

template<class FA, class B>
using rebind_t = typename type_constructor_traits<FA>::template rebind<B>;

namespace detail {

template<class Fn, class... Args>
using call_result_t = typename std::decay<decltype(std::declval<Fn const&>()(std::declval<Args const&>()...))>::type;

// std::move, which is constexpr only from C++14.
template<class T>
constexpr typename std::remove_reference<T>::type&& move(T&& t) noexcept
{
  return static_cast<typename std::remove_reference<T>::type&&>(t);
}

// A function is held by pointer: MSVC warns (C4180) on const written on a function type, and fails to
// constant-evaluate reads of a reference-to-function member.
template<class F, bool = std::is_function<F>::value>
struct callable_ref {
  using type = F const&;
};

template<class F>
struct callable_ref<F, true> {
  using type = F*;
};

}  // namespace detail

template<class FA, class Fn>
using fmap_result_t = rebind_t<FA, detail::call_result_t<Fn, value_type_t<FA>>>;

template<class FA, class FB, class Fn>
using map2_result_t = rebind_t<FA, detail::call_result_t<Fn, value_type_t<FA>, value_type_t<FB>>>;

template<class FA, class Fn>
using traverse_result_t = rebind_t<detail::call_result_t<Fn, value_type_t<FA>>, rebind_t<FA, value_type_t<detail::call_result_t<Fn, value_type_t<FA>>>>>;

// Specializations provide static fmap_result_t<FA, Fn> fmap(FA const&, Fn const&).
template<class FA>
struct functor_traits {};

// Specializations provide static B fold_left(FA const&, B init, Fn const&), computing f(...f(f(init, a0), a1)..., an).
template<class FA>
struct foldable_traits {};

// Specializations provide static FA pure(value_type_t<FA> const&) and static map2_result_t<FA, FB, Fn> map2(FA, FB, Fn const&).
template<class FA>
struct applicative_traits {};

// Specializations provide static traverse_result_t<FA, Fn> traverse(FA const&, Fn const&), where f(a) has an applicative instance.
template<class FA>
struct traversable_traits {};

namespace detail {

struct identity_fn {
  template<class T>
  constexpr T const& operator()(T const& x) const noexcept
  {
    return x;
  }
};

template<class Op, class Fn, class R>
struct fold_map_step {
  typename callable_ref<Op>::type op;
  typename callable_ref<Fn>::type f;

  template<class A>
  constexpr R operator()(R acc, A const& a) const
  {
    return R(op(detail::move(acc), f(a)));
  }
};

}  // namespace detail

template<class FA, class Fn>
constexpr fmap_result_t<FA, Fn> fmap(FA const& fa, Fn const& f)
{
  return functor_traits<FA>::fmap(fa, f);
}

template<class FA, class B, class Fn>
constexpr B fold_left(FA const& fa, B init, Fn const& f)
{
  return foldable_traits<FA>::fold_left(fa, detail::move(init), f);
}

template<class Instances = instances::lenient, class Op, class FA, class Fn>
constexpr detail::call_result_t<Fn, value_type_t<FA>> fold_map(Op const& op, FA const& fa, Fn const& f)
{
  using result_type = detail::call_result_t<Fn, value_type_t<FA>>;
  static_assert((detail::checked_operation_laws<Op, result_type, Instances>::value & structures::monoid) == structures::monoid, "fold_map requires a monoid");
  return cats::fold_left(fa, identity_element<result_type>(op), detail::fold_map_step<Op, Fn, result_type>{op, f});
}

template<class Op, class Instances = instances::lenient, class FA, class Fn>
constexpr detail::call_result_t<Fn, value_type_t<FA>> fold_map(FA const& fa, Fn const& f)
{
  return cats::fold_map<Instances>(detail::make_stateless_operation<Op>(), fa, f);
}

template<class Instances = instances::lenient, class Op, class FA>
constexpr value_type_t<FA> fold(Op const& op, FA const& fa)
{
  return cats::fold_map<Instances>(op, fa, detail::identity_fn());
}

template<class Op, class Instances = instances::lenient, class FA>
constexpr value_type_t<FA> fold(FA const& fa)
{
  return cats::fold<Instances>(detail::make_stateless_operation<Op>(), fa);
}

template<class FA>
constexpr FA pure(value_type_t<FA> const& a)
{
  return applicative_traits<FA>::pure(a);
}

template<class FA, class FB, class Fn>
constexpr map2_result_t<FA, FB, Fn> map2(FA fa, FB fb, Fn const& f)
{
  static_assert(std::is_same<rebind_t<FA, value_type_t<FB>>, FB>::value, "map2 requires both arguments to share a type constructor");
  return applicative_traits<FA>::map2(detail::move(fa), detail::move(fb), f);
}

template<class FA, class Fn>
constexpr traverse_result_t<FA, Fn> traverse(FA const& fa, Fn const& f)
{
  return traversable_traits<FA>::traverse(fa, f);
}

template<class FGA>
constexpr traverse_result_t<FGA, detail::identity_fn> sequence(FGA const& fga)
{
  return cats::traverse(fga, detail::identity_fn());
}

#if defined(__cpp_lib_constexpr_vector)
#  define YK_CATS_DETAIL_CONSTEXPR_VECTOR constexpr
#else
#  define YK_CATS_DETAIL_CONSTEXPR_VECTOR
#endif

namespace detail {

struct push_back_fn {
  template<class Container, class T>
  YK_CATS_DETAIL_CONSTEXPR_VECTOR Container operator()(Container c, T x) const
  {
    c.push_back(detail::move(x));
    return c;
  }
};

}  // namespace detail

template<class A, class Alloc>
struct type_constructor_traits<std::vector<A, Alloc>> {
  using value_type = A;
  template<class B>
  using rebind = std::vector<B, typename std::allocator_traits<Alloc>::template rebind_alloc<B>>;
};

template<class A, class Alloc>
struct functor_traits<std::vector<A, Alloc>> {
  template<class Fn>
  static YK_CATS_DETAIL_CONSTEXPR_VECTOR fmap_result_t<std::vector<A, Alloc>, Fn> fmap(std::vector<A, Alloc> const& fa, Fn const& f)
  {
    fmap_result_t<std::vector<A, Alloc>, Fn> result;
    result.reserve(fa.size());
    for (auto const& a : fa) result.push_back(f(a));
    return result;
  }
};

template<class A, class Alloc>
struct foldable_traits<std::vector<A, Alloc>> {
  template<class B, class Fn>
  static YK_CATS_DETAIL_CONSTEXPR_VECTOR B fold_left(std::vector<A, Alloc> const& fa, B init, Fn const& f)
  {
    for (auto const& a : fa) init = f(detail::move(init), a);
    return init;
  }
};

// The cartesian product, as for List in Scala's cats.
template<class A, class Alloc>
struct applicative_traits<std::vector<A, Alloc>> {
  static YK_CATS_DETAIL_CONSTEXPR_VECTOR std::vector<A, Alloc> pure(A const& a) { return std::vector<A, Alloc>(1, a); }

  template<class FB, class Fn>
  static YK_CATS_DETAIL_CONSTEXPR_VECTOR map2_result_t<std::vector<A, Alloc>, FB, Fn> map2(std::vector<A, Alloc> fa, FB fb, Fn const& f)
  {
    map2_result_t<std::vector<A, Alloc>, FB, Fn> result;
    result.reserve(fa.size() * fb.size());
    for (auto const& a : fa) {
      for (auto const& b : fb) result.push_back(f(a, b));
    }
    return result;
  }
};

template<class A, class Alloc>
struct traversable_traits<std::vector<A, Alloc>> {
  template<class Fn>
  static YK_CATS_DETAIL_CONSTEXPR_VECTOR traverse_result_t<std::vector<A, Alloc>, Fn> traverse(std::vector<A, Alloc> const& fa, Fn const& f)
  {
    using result_type = traverse_result_t<std::vector<A, Alloc>, Fn>;
    result_type result = cats::pure<result_type>(value_type_t<result_type>());
    for (auto const& a : fa) result = cats::map2(detail::move(result), f(a), detail::push_back_fn());
    return result;
  }
};

#undef YK_CATS_DETAIL_CONSTEXPR_VECTOR

#if defined(__cpp_lib_optional)

namespace detail {

template<class T>
struct make_optional_fn {
  template<class U>
  constexpr std::optional<T> operator()(U const& x) const
  {
    return std::optional<T>(x);
  }
};

}  // namespace detail

template<class A>
struct type_constructor_traits<std::optional<A>> {
  using value_type = A;
  template<class B>
  using rebind = std::optional<B>;
};

template<class A>
struct functor_traits<std::optional<A>> {
  template<class Fn>
  static constexpr fmap_result_t<std::optional<A>, Fn> fmap(std::optional<A> const& fa, Fn const& f)
  {
    return fa ? fmap_result_t<std::optional<A>, Fn>(f(*fa)) : std::nullopt;
  }
};

template<class A>
struct foldable_traits<std::optional<A>> {
  template<class B, class Fn>
  static constexpr B fold_left(std::optional<A> const& fa, B init, Fn const& f)
  {
    if (fa) return B(f(detail::move(init), *fa));
    return init;
  }
};

template<class A>
struct applicative_traits<std::optional<A>> {
  static constexpr std::optional<A> pure(A const& a) { return std::optional<A>(a); }

  template<class FB, class Fn>
  static constexpr map2_result_t<std::optional<A>, FB, Fn> map2(std::optional<A> fa, FB fb, Fn const& f)
  {
    return fa && fb ? map2_result_t<std::optional<A>, FB, Fn>(f(*detail::move(fa), *detail::move(fb))) : std::nullopt;
  }
};

template<class A>
struct traversable_traits<std::optional<A>> {
  template<class Fn>
  static constexpr traverse_result_t<std::optional<A>, Fn> traverse(std::optional<A> const& fa, Fn const& f)
  {
    using result_type = traverse_result_t<std::optional<A>, Fn>;
    using optional_type = value_type_t<result_type>;
    return fa ? cats::fmap(f(*fa), detail::make_optional_fn<value_type_t<optional_type>>()) : cats::pure<result_type>(optional_type());
  }
};

#endif

}  // namespace cats

}  // namespace yk

#endif  // YK_ZZ_CATS_HPP
