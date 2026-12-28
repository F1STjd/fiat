export module fiat:operations;

import std;

import :trace;

namespace fiat
{

export struct plus
{
  template<scalar Type>
  constexpr
  auto
  operator ()(value<Type> left, value<Type> right) const -> value<Type>
  { return left + right; }
};

export struct minus
{
  template<scalar Type>
  constexpr
  auto
  operator ()(value<Type> left, value<Type> right) const -> value<Type>
  { return left - right; }
};

export struct multiplies
{
  template<scalar Type>
  constexpr
  auto
  operator ()(value<Type> left, value<Type> right) const -> value<Type>
  { return left * right; }
};

export struct divides
{
  template<scalar Type>
  constexpr
  auto
  operator ()(value<Type> left, value<Type> right) const -> value<Type>
  { return left / right; }
};

export struct minimum
{
  template<scalar Type>
  constexpr
  auto
  operator ()(value<Type> left, value<Type> right) const -> value<Type>
  { return min(left, right); }
};

export struct maximum
{
  template<scalar Type>
  constexpr
  auto
  operator ()(value<Type> left, value<Type> right) const -> value<Type>
  { return max(left, right); }
};

export struct square
{
  template<scalar Type>
  constexpr
  auto
  operator ()(const value<Type>& operand) const -> value<Type>
  { return operand * operand; }
};

export struct negate
{
  template<scalar Type>
  constexpr
  auto
  operator ()(const value<Type>& operand) const -> value<Type>
  { return -operand; }
};

export struct absolute
{
  template<scalar Type>
  constexpr
  auto
  operator ()(const value<Type>& operand) const -> value<Type>
  { return abs(operand); }
};

export struct identity
{
  template<scalar Type>
  constexpr
  auto
  operator ()(const value<Type>& operand) const -> value<Type>
  { return operand; }
};

export template<std::uint32_t Bits>
struct digit
{
  static_assert(
    Bits >= 1U && Bits < 32U, "fiat::digit bits must be inside [1, 32)");
  static constexpr std::uint32_t bits {Bits};
  static constexpr std::uint32_t mask {
    std::uint32_t {(1ULL << Bits) - 1ULL},
  };

  using argument_tuple = std::tuple<std::uint32_t>;

  template<unsigned_scalar Key>
  constexpr
  auto
  operator ()(const value<Key>& key, const value<std::uint32_t>& shift) const
    -> value<std::uint32_t>
  {
    if constexpr (std::same_as<Key, std::uint32_t>)
    {
      return (key >> shift) & mask;
    }
    else
    {
      return static_cast<value<std::uint32_t>>(
        (key >> shift) & std::uint64_t {mask});
    }
  }
};

export template<std::uint32_t Count>
struct companions_t
{
  static_assert(Count <= 1U, "fiat::companions count must be 0 or 1");
  static constexpr std::uint32_t count {Count};
};

export template<std::uint32_t Count>
inline constexpr companions_t<Count> companions {};

export template<class Type>
concept companions_tag = std::same_as<Type, companions_t<Type::count>>;

export template<class Type>
concept digit_width_tag = std::same_as<Type, digit<Type::bits>>;

export struct greater
{
  template<scalar Type>
  constexpr
  auto
  operator ()(value<Type> left, value<Type> right) const -> value<bool>
  { return left > right; }
};

export struct greater_equal
{
  template<scalar Type>
  constexpr
  auto
  operator ()(value<Type> left, value<Type> right) const -> value<bool>
  { return left >= right; }
};

export struct less
{
  template<scalar Type>
  constexpr
  auto
  operator ()(value<Type> left, value<Type> right) const -> value<bool>
  { return left < right; }
};

export struct less_equal
{
  template<scalar Type>
  constexpr
  auto
  operator ()(value<Type> left, value<Type> right) const -> value<bool>
  { return left <= right; }
};

export struct equal
{
  template<scalar Type>
  constexpr
  auto
  operator ()(value<Type> left, value<Type> right) const -> value<bool>
  { return left == right; }
};

export struct not_equal
{
  template<scalar Type>
  constexpr
  auto
  operator ()(value<Type> left, value<Type> right) const -> value<bool>
  { return left != right; }
};

} // namespace fiat
