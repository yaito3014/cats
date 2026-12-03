#ifndef YK_ZZ_CATS_LAW_CHECKS_HPP
#define YK_ZZ_CATS_LAW_CHECKS_HPP

#include <yk/cats.hpp>

#include <cstddef>
#include <tuple>
#include <type_traits>
#include <utility>

namespace yk {

namespace cats {

namespace detail {

template<class A>
struct id {
  A value;
};

// G<H<A>> as an applicative over A.
template<class GHA>
struct nested {
  GHA value;
};

}  // namespace detail

template<class A>
struct type_constructor_traits<detail::id<A>> {
  using value_type = A;
  template<class B>
  using rebind = detail::id<B>;
};

template<class A>
struct functor_traits<detail::id<A>> {
  template<class Fn>
  static constexpr fmap_result_t<detail::id<A>, Fn> fmap(detail::id<A> const& fa, Fn const& f)
  {
    return fmap_result_t<detail::id<A>, Fn>{f(fa.value)};
  }
};

template<class A>
struct applicative_traits<detail::id<A>> {
  static constexpr detail::id<A> pure(A const& a) { return detail::id<A>{a}; }

  template<class FB, class Fn>
  static constexpr map2_result_t<detail::id<A>, FB, Fn> map2(detail::id<A> fa, FB fb, Fn const& f)
  {
    return map2_result_t<detail::id<A>, FB, Fn>{f(detail::move(fa.value), detail::move(fb.value))};
  }
};

template<class GHA>
struct type_constructor_traits<detail::nested<GHA>> {
  using value_type = value_type_t<value_type_t<GHA>>;
  template<class B>
  using rebind = detail::nested<rebind_t<GHA, rebind_t<value_type_t<GHA>, B>>>;
};

namespace detail {

template<class Fn>
struct lift_fmap {
  typename callable_ref<Fn>::type f;

  template<class HA>
  constexpr fmap_result_t<HA, Fn> operator()(HA const& ha) const
  {
    return cats::fmap(ha, f);
  }
};

template<class Fn>
struct lift_map2 {
  typename callable_ref<Fn>::type f;

  template<class HA, class HB>
  constexpr map2_result_t<HA, HB, Fn> operator()(HA ha, HB hb) const
  {
    return cats::map2(detail::move(ha), detail::move(hb), f);
  }
};

}  // namespace detail

template<class GHA>
struct functor_traits<detail::nested<GHA>> {
  template<class Fn>
  static constexpr fmap_result_t<detail::nested<GHA>, Fn> fmap(detail::nested<GHA> const& fa, Fn const& f)
  {
    return fmap_result_t<detail::nested<GHA>, Fn>{cats::fmap(fa.value, detail::lift_fmap<Fn>{f})};
  }
};

template<class GHA>
struct applicative_traits<detail::nested<GHA>> {
  static constexpr detail::nested<GHA> pure(value_type_t<detail::nested<GHA>> const& a)
  {
    return detail::nested<GHA>{cats::pure<GHA>(cats::pure<value_type_t<GHA>>(a))};
  }

  template<class FB, class Fn>
  static constexpr map2_result_t<detail::nested<GHA>, FB, Fn> map2(detail::nested<GHA> fa, FB fb, Fn const& f)
  {
    return map2_result_t<detail::nested<GHA>, FB, Fn>{cats::map2(detail::move(fa.value), detail::move(fb.value), detail::lift_map2<Fn>{f})};
  }
};

namespace detail {

template<class G, class F>
struct composed {
  typename callable_ref<G>::type g;
  typename callable_ref<F>::type f;

  template<class A>
  constexpr call_result_t<G, call_result_t<F, A>> operator()(A const& a) const
  {
    return g(f(a));
  }
};

template<class F>
struct wrap_id {
  typename callable_ref<F>::type f;

  template<class A>
  constexpr id<call_result_t<F, A>> operator()(A const& a) const
  {
    return id<call_result_t<F, A>>{f(a)};
  }
};

template<class F, class G>
struct wrap_nested {
  typename callable_ref<F>::type f;
  typename callable_ref<G>::type g;

  template<class A>
  constexpr nested<fmap_result_t<call_result_t<F, A>, G>> operator()(A const& a) const
  {
    return nested<fmap_result_t<call_result_t<F, A>, G>>{cats::fmap(f(a), g)};
  }
};

template<class G>
struct traverse_with {
  typename callable_ref<G>::type g;

  template<class FB>
  constexpr traverse_result_t<FB, G> operator()(FB const& fb) const
  {
    return cats::traverse(fb, g);
  }
};

using unit = std::tuple<>;

struct first_fn {
  template<class A, class B>
  constexpr A operator()(A const& a, B const&) const
  {
    return a;
  }
};

struct second_fn {
  template<class A, class B>
  constexpr B operator()(A const&, B const& b) const
  {
    return b;
  }
};

template<class Fn>
struct apply_first {
  typename callable_ref<Fn>::type f;

  template<class A, class B>
  constexpr call_result_t<Fn, A> operator()(A const& a, B const&) const
  {
    return f(a);
  }
};

struct make_pair_fn {
  template<class A, class B>
  constexpr std::pair<A, B> operator()(A const& a, B const& b) const
  {
    return std::pair<A, B>(a, b);
  }
};

struct flatten_left_fn {
  template<class A, class B, class C>
  constexpr std::tuple<A, B, C> operator()(std::pair<A, B> const& ab, C const& c) const
  {
    return std::tuple<A, B, C>(ab.first, ab.second, c);
  }
};

struct flatten_right_fn {
  template<class A, class B, class C>
  constexpr std::tuple<A, B, C> operator()(A const& a, std::pair<B, C> const& bc) const
  {
    return std::tuple<A, B, C>(a, bc.first, bc.second);
  }
};

template<class FA, class FB, class FC>
using triple_t = rebind_t<FA, std::tuple<value_type_t<FA>, value_type_t<FB>, value_type_t<FC>>>;

}  // namespace detail

namespace law_checks {

// The two sides of a law instantiated at sample values; the law holds there iff they are equal.
template<class T>
struct equation {
  T lhs;
  T rhs;

  constexpr bool holds() const { return lhs == rhs; }
};

// fmap(fa, x -> x) == fa
template<class FA>
constexpr equation<FA> functor_identity(FA const& fa)
{
  return equation<FA>{cats::fmap(fa, detail::identity_fn()), fa};
}

// fmap(fmap(fa, f), g) == fmap(fa, x -> g(f(x)))
template<class FA, class F, class G>
constexpr equation<fmap_result_t<fmap_result_t<FA, F>, G>> functor_composition(FA const& fa, F const& f, G const& g)
{
  return equation<fmap_result_t<fmap_result_t<FA, F>, G>>{cats::fmap(cats::fmap(fa, f), g), cats::fmap(fa, detail::composed<G, F>{g, f})};
}

// map2(pure(a), pure(b), f) == pure(f(a, b))
template<class FA, class B, class Fn>
constexpr equation<map2_result_t<FA, rebind_t<FA, B>, Fn>> applicative_homomorphism(value_type_t<FA> const& a, B const& b, Fn const& f)
{
  using result_type = map2_result_t<FA, rebind_t<FA, B>, Fn>;
  return equation<result_type>{cats::map2(cats::pure<FA>(a), cats::pure<rebind_t<FA, B>>(b), f), cats::pure<result_type>(f(a, b))};
}

// map2(pure(()), fa, (_, a) -> a) == fa
template<class FA>
constexpr equation<FA> applicative_left_identity(FA const& fa)
{
  return equation<FA>{cats::map2(cats::pure<rebind_t<FA, detail::unit>>(detail::unit()), fa, detail::second_fn()), fa};
}

// map2(fa, pure(()), (a, _) -> a) == fa
template<class FA>
constexpr equation<FA> applicative_right_identity(FA const& fa)
{
  return equation<FA>{cats::map2(fa, cats::pure<rebind_t<FA, detail::unit>>(detail::unit()), detail::first_fn()), fa};
}

// map2(map2(fa, fb, pair), fc, flatten) == map2(fa, map2(fb, fc, pair), flatten)
template<class FA, class FB, class FC>
constexpr equation<detail::triple_t<FA, FB, FC>> applicative_associativity(FA const& fa, FB const& fb, FC const& fc)
{
  return equation<detail::triple_t<FA, FB, FC>>{
      cats::map2(cats::map2(fa, fb, detail::make_pair_fn()), fc, detail::flatten_left_fn()),
      cats::map2(fa, cats::map2(fb, fc, detail::make_pair_fn()), detail::flatten_right_fn())
  };
}

// fmap(fa, f) == map2(fa, pure(()), (a, _) -> f(a))
template<class FA, class Fn>
constexpr equation<fmap_result_t<FA, Fn>> applicative_fmap(FA const& fa, Fn const& f)
{
  return equation<fmap_result_t<FA, Fn>>{cats::fmap(fa, f), cats::map2(fa, cats::pure<rebind_t<FA, detail::unit>>(detail::unit()), detail::apply_first<Fn>{f})};
}

// traverse in the identity applicative is fmap:
// traverse(fa, x -> id(f(x))) == id(fmap(fa, f))
template<class FA, class Fn>
constexpr equation<fmap_result_t<FA, Fn>> traverse_identity(FA const& fa, Fn const& f)
{
  return equation<fmap_result_t<FA, Fn>>{cats::traverse(fa, detail::wrap_id<Fn>{f}).value, cats::fmap(fa, f)};
}

// Traversing with f and then g is one traversal in the nested applicative G<H<_>>:
// traverse(fa, x -> nested(fmap(f(x), g))) == nested(fmap(traverse(fa, f), fb -> traverse(fb, g)))
template<class FA, class F, class G>
constexpr equation<fmap_result_t<traverse_result_t<FA, F>, detail::traverse_with<G>>> traverse_composition(FA const& fa, F const& f, G const& g)
{
  return equation<fmap_result_t<traverse_result_t<FA, F>, detail::traverse_with<G>>>{
      cats::traverse(fa, detail::wrap_nested<F, G>{f, g}).value, cats::fmap(cats::traverse(fa, f), detail::traverse_with<G>{g})
  };
}

// For an applicative transformation t (t(pure(a)) == pure(a) and t(map2(x, y, h)) == map2(t(x), t(y), h)):
// t(traverse(fa, f)) == traverse(fa, x -> t(f(x)))
template<class FA, class Fn, class T>
constexpr equation<traverse_result_t<FA, detail::composed<T, Fn>>> traverse_naturality(FA const& fa, Fn const& f, T const& t)
{
  return equation<traverse_result_t<FA, detail::composed<T, Fn>>>{t(cats::traverse(fa, f)), cats::traverse(fa, detail::composed<T, Fn>{t, f})};
}

// A law requiring value to be one of two values, instantiated at sample values.
template<class T>
struct one_of {
  T value;
  T first;
  T second;

  constexpr bool holds() const { return value == first || value == second; }
};

// op(op(a, b), c) == op(a, op(b, c))
template<class Op, class T>
constexpr equation<T> operation_associativity(Op const& op, T const& a, T const& b, T const& c)
{
  return equation<T>{op(op(a, b), c), op(a, op(b, c))};
}

// op(e, a) == a
template<class Op, class T>
constexpr equation<T> operation_left_identity(Op const& op, T const& a)
{
  return equation<T>{op(cats::identity_element<T>(op), a), a};
}

// op(a, e) == a
template<class Op, class T>
constexpr equation<T> operation_right_identity(Op const& op, T const& a)
{
  return equation<T>{op(a, cats::identity_element<T>(op)), a};
}

// op(inverse(a), a) == e
template<class Op, class T>
constexpr equation<T> operation_left_inverse(Op const& op, T const& a)
{
  return equation<T>{op(cats::inverse(op, a), a), cats::identity_element<T>(op)};
}

// op(a, inverse(a)) == e
template<class Op, class T>
constexpr equation<T> operation_right_inverse(Op const& op, T const& a)
{
  return equation<T>{op(a, cats::inverse(op, a)), cats::identity_element<T>(op)};
}

// op(a, b) == op(b, a)
template<class Op, class T>
constexpr equation<T> operation_commutativity(Op const& op, T const& a, T const& b)
{
  return equation<T>{op(a, b), op(b, a)};
}

// op(a, a) == a
template<class Op, class T>
constexpr equation<T> operation_idempotence(Op const& op, T const& a)
{
  return equation<T>{op(a, a), a};
}

// op(a, b) is a or b
template<class Op, class T>
constexpr one_of<T> operation_selectivity(Op const& op, T const& a, T const& b)
{
  return one_of<T>{op(a, b), a, b};
}

}  // namespace law_checks

namespace detail {

template<class T, std::size_t N>
struct sample_set {
  T values[N];
};

template<class Check, class T>
struct bound_check {
  Check check;
  T first;

  template<class Op, class... Ts>
  constexpr bool operator()(Op const& op, Ts const&... rest) const
  {
    return check(op, first, rest...);
  }
};

// Whether check holds for every choice of Arity samples, with repetition.
template<std::size_t Arity>
struct for_all_samples {
  template<class Check, class Op, class T, std::size_t N>
  static constexpr bool holds(Check const& check, Op const& op, sample_set<T, N> const& xs, std::size_t i = 0)
  {
    return i == N || (for_all_samples<Arity - 1>::holds(bound_check<Check, T>{check, xs.values[i]}, op, xs) && holds(check, op, xs, i + 1));
  }
};

template<>
struct for_all_samples<0> {
  template<class Check, class Op, class T, std::size_t N>
  static constexpr bool holds(Check const& check, Op const& op, sample_set<T, N> const&)
  {
    return check(op);
  }
};

// Instantiates nothing of check unless the law is declared, since checking it may need an identity element or inverses.
template<bool Declared, std::size_t Arity>
struct for_all_samples_if_declared : for_all_samples<Arity> {};

template<std::size_t Arity>
struct for_all_samples_if_declared<false, Arity> {
  template<class Check, class Op, class T, std::size_t N>
  static constexpr bool holds(Check const&, Op const&, sample_set<T, N> const&)
  {
    return true;
  }
};

struct associativity_check {
  template<class Op, class T>
  constexpr bool operator()(Op const& op, T const& a, T const& b, T const& c) const
  {
    return law_checks::operation_associativity(op, a, b, c).holds();
  }
};

struct identity_check {
  template<class Op, class T>
  constexpr bool operator()(Op const& op, T const& a) const
  {
    return law_checks::operation_left_identity(op, a).holds() && law_checks::operation_right_identity(op, a).holds();
  }
};

struct inverse_check {
  template<class Op, class T>
  constexpr bool operator()(Op const& op, T const& a) const
  {
    return law_checks::operation_left_inverse(op, a).holds() && law_checks::operation_right_inverse(op, a).holds();
  }
};

struct commutativity_check {
  template<class Op, class T>
  constexpr bool operator()(Op const& op, T const& a, T const& b) const
  {
    return law_checks::operation_commutativity(op, a, b).holds();
  }
};

struct idempotence_check {
  template<class Op, class T>
  constexpr bool operator()(Op const& op, T const& a) const
  {
    return law_checks::operation_idempotence(op, a).holds();
  }
};

struct selectivity_check {
  template<class Op, class T>
  constexpr bool operator()(Op const& op, T const& a, T const& b) const
  {
    return law_checks::operation_selectivity(op, a, b).holds();
  }
};

template<law_set Laws, class Op, class T, std::size_t N>
constexpr bool declared_laws_hold(Op const& op, sample_set<T, N> const& xs)
{
  return for_all_samples_if_declared<(Laws & laws::associative) != 0, 3>::holds(associativity_check(), op, xs)
         && for_all_samples_if_declared<(Laws & laws::unital) != 0, 1>::holds(identity_check(), op, xs)
         && for_all_samples_if_declared<(Laws & structures::group) == structures::group, 1>::holds(inverse_check(), op, xs)
         && for_all_samples_if_declared<(Laws & laws::commutative) != 0, 2>::holds(commutativity_check(), op, xs)
         && for_all_samples_if_declared<(Laws & laws::idempotent) != 0, 1>::holds(idempotence_check(), op, xs)
         && for_all_samples_if_declared<(Laws & laws::selective) != 0, 2>::holds(selectivity_check(), op, xs);
}

}  // namespace detail

namespace law_checks {

// Whether every law declared for op on T holds for every choice of the samples.
// Divisibility is checked through the inverse laws, which imply it only in a group.
template<class Instances = instances::lenient, class Op, class T, class... Ts>
constexpr bool operation_declared_laws_hold(Op const& op, T const& sample, Ts const&... samples)
{
  return detail::declared_laws_hold<detail::checked_operation_laws<Op, T, Instances>::value>(
      op, detail::sample_set<T, 1 + sizeof...(Ts)>{{sample, samples...}}
  );
}

}  // namespace law_checks

}  // namespace cats

}  // namespace yk

#endif  // YK_ZZ_CATS_LAW_CHECKS_HPP
