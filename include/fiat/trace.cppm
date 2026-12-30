export module fiat:trace;

import std;

namespace fiat
{

#if defined(__STD_FLOAT16_T__)
export using float16 = std::float16_t;
#else
export using float16 = _Float16;
#endif

export template<class Type>
concept scalar =
  std::same_as<Type, float16> ||
  std::same_as<Type, float> ||
  std::same_as<Type, std::int32_t> ||
  std::same_as<Type, std::uint32_t> ||
  std::same_as<Type, double> ||
  std::same_as<Type, std::int64_t> ||
  std::same_as<Type, std::uint64_t>;

export template<class Type>
concept unsigned_scalar =
  std::same_as<Type, std::uint32_t> || std::same_as<Type, std::uint64_t>;

export enum class scalar_kind : std::uint8_t
{
  float32,
  float16,
  int32,
  uint32,
  float64,
  int64,
  uint64,
};

export struct scalar_properties
{
  scalar_kind      kind {};
  std::string_view name {};
  std::string_view template_name {};
  std::uint32_t    bits {};
  std::size_t      bytes {};
  std::size_t      words {};
  bool             floating {};
  bool             signed_integer {};
};

export constexpr
auto
properties_of(scalar_kind kind) noexcept -> scalar_properties
{
  constexpr std::array table {
    scalar_properties {
      .kind           = scalar_kind::float32,
      .name           = "float",
      .template_name  = "float",
      .bits           = 32U,
      .bytes          = 4UZ,
      .words          = 1UZ,
      .floating       = true,
      .signed_integer = false,
    },
    scalar_properties {
      .kind           = scalar_kind::float16,
      .name           = "float16",
      .template_name  = "float16",
      .bits           = 16U,
      .bytes          = 2UZ,
      .words          = 1UZ,
      .floating       = true,
      .signed_integer = false,
    },
    scalar_properties {
      .kind           = scalar_kind::int32,
      .name           = "std::int32_t",
      .template_name  = "int",
      .bits           = 32U,
      .bytes          = 4UZ,
      .words          = 1UZ,
      .floating       = false,
      .signed_integer = true,
    },
    scalar_properties {
      .kind           = scalar_kind::uint32,
      .name           = "std::uint32_t",
      .template_name  = "uint",
      .bits           = 32U,
      .bytes          = 4UZ,
      .words          = 1UZ,
      .floating       = false,
      .signed_integer = false,
    },
    scalar_properties {
      .kind           = scalar_kind::float64,
      .name           = "double",
      .template_name  = "double",
      .bits           = 64U,
      .bytes          = 8UZ,
      .words          = 2UZ,
      .floating       = true,
      .signed_integer = false,
    },
    scalar_properties {
      .kind           = scalar_kind::int64,
      .name           = "std::int64_t",
      .template_name  = "int64",
      .bits           = 64U,
      .bytes          = 8UZ,
      .words          = 2UZ,
      .floating       = false,
      .signed_integer = true,
    },
    scalar_properties {
      .kind           = scalar_kind::uint64,
      .name           = "std::uint64_t",
      .template_name  = "uint64",
      .bits           = 64U,
      .bytes          = 8UZ,
      .words          = 2UZ,
      .floating       = false,
      .signed_integer = false,
    },
  };
  return table[ std::to_underlying(kind) ];
}

export template<scalar Type>
inline constexpr scalar_kind kind_of =
  std::same_as<Type, float>           ? scalar_kind::float32
  : std::same_as<Type, float16>       ? scalar_kind::float16
  : std::same_as<Type, std::int32_t>  ? scalar_kind::int32
  : std::same_as<Type, std::uint32_t> ? scalar_kind::uint32
  : std::same_as<Type, double>        ? scalar_kind::float64
  : std::same_as<Type, std::int64_t>
    ? scalar_kind::int64
    : scalar_kind::uint64;

export template<scalar Type>
inline constexpr std::size_t word_count_of = properties_of(kind_of<Type>).words;

template<class Type>
consteval
auto
scalar_word_count() noexcept -> std::size_t
{
  if constexpr (scalar<Type>) { return properties_of(kind_of<Type>).words; }
  else
  {
    return 0UZ;
  }
}

export template<class Tuple>
inline constexpr std::size_t argument_words {0UZ};

export template<class... Arguments>
inline constexpr std::size_t argument_words<std::tuple<Arguments...>> {
  (0UZ + ... + scalar_word_count<Arguments>()),
};

export enum class operation : std::uint8_t
{
  parameter,
  constant,
  add,
  subtract,
  multiply,
  divide,
  shift_right,
  bitwise_and,
  negate,
  minimum,
  maximum,
  abs,
  compare,
  select,
  result,
  argument_address,
  argument_load,
  argument_pack,
  argument_cast,
  uniform_load,
  convert_unsigned,
};

enum class comparison : std::uint32_t
{
  greater,
  greater_equal,
  less,
  less_equal,
  equal,
  not_equal,
};

inline constexpr std::uint32_t bespoke_argument_member {4U};
inline constexpr std::uint32_t uniform_port_member {2U};
inline constexpr std::uint32_t uniform_argument_member {5U};

export struct instruction
{
  operation     code {};
  scalar_kind   kind {};
  std::uint32_t result {};
  std::uint32_t left {};
  std::uint32_t right {};
  std::uint64_t literal {};
};

namespace detail
{

class recorder
{
public:
  constexpr recorder() = default;

  explicit constexpr recorder(std::uint32_t argument_member)
  : argument_member_ {argument_member}
  {}

  constexpr
  auto
  emit_parameter(scalar_kind kind) -> std::uint32_t
  { return push(operation::parameter, kind, 0U, 0U, 0ULL); }

  constexpr
  auto
  emit_argument(scalar_kind kind, std::uint32_t slot) -> std::uint32_t
  {
    const auto member    = emit_constant(scalar_kind::uint32, argument_member_);
    const auto low_index = emit_constant(scalar_kind::uint32, slot);
    const auto low_address = push(
      operation::argument_address, scalar_kind::uint32, member, low_index, 0ULL);
    const auto low_bits = push(
      operation::argument_load, scalar_kind::uint32, low_address, 0U, 0ULL);
    if (properties_of(kind).words == 1UZ)
    {
      if (kind == scalar_kind::uint32) { return low_bits; }
      return push(operation::argument_cast, kind, low_bits, 0U, 0ULL);
    }
    const auto high_index   = emit_constant(scalar_kind::uint32, slot + 1U);
    const auto high_address = push(
      operation::argument_address,
      scalar_kind::uint32,
      member,
      high_index,
      0ULL);
    const auto high_bits = push(
      operation::argument_load, scalar_kind::uint32, high_address, 0U, 0ULL);
    const auto pair =
      push(operation::argument_pack, kind, low_bits, high_bits, 0ULL);
    return push(operation::argument_cast, kind, pair, 0U, 0ULL);
  }

  constexpr
  auto
  emit_uniform(scalar_kind kind, std::uint32_t port_member) -> std::uint32_t
  {
    const auto member  = emit_constant(scalar_kind::uint32, port_member);
    next_id_          += 2U;
    return push(operation::uniform_load, kind, member, 0U, 0ULL);
  }

  constexpr
  auto
  emit_constant(scalar_kind kind, std::uint64_t literal) -> std::uint32_t
  {
    const auto found = std::ranges::find_if(
      instructions_, [ & ](const instruction& item) -> bool {
        return item.code == operation::constant &&
               item.kind == kind &&
               item.literal == literal;
      });
    if (found != instructions_.end()) { return found->result; }
    return push(operation::constant, kind, 0U, 0U, literal);
  }

  constexpr
  auto
  emit_unary(operation code, scalar_kind kind, std::uint32_t operand)
    -> std::uint32_t
  { return push(code, kind, operand, 0U, 0ULL); }

  constexpr
  auto
  emit_binary(
    operation code, scalar_kind kind, std::uint32_t left, std::uint32_t right)
    -> std::uint32_t
  { return push(code, kind, left, right, 0ULL); }

  constexpr
  auto
  emit_compare(
    comparison    relation,
    scalar_kind   kind,
    std::uint32_t left,
    std::uint32_t right) -> std::uint32_t
  {
    return push(
      operation::compare, kind, left, right, std::to_underlying(relation));
  }

  constexpr
  auto
  emit_select(
    scalar_kind   kind,
    std::uint32_t condition,
    std::uint32_t if_true,
    std::uint32_t if_false) -> std::uint32_t
  { return push(operation::select, kind, if_true, if_false, condition); }

  constexpr
  void
  emit_result(scalar_kind kind, std::uint32_t operand)
  {
    instructions_.push_back({
      .code    = operation::result,
      .kind    = kind,
      .result  = 0U,
      .left    = operand,
      .right   = 0U,
      .literal = 0ULL,
    });
  }

  [[nodiscard]]
  constexpr
  auto
  instructions() && -> std::vector<instruction>
  { return std::move(instructions_); }

private:
  constexpr
  auto
  push(
    operation     code,
    scalar_kind   kind,
    std::uint32_t left,
    std::uint32_t right,
    std::uint64_t literal) -> std::uint32_t
  {
    const std::uint32_t result = next_id_++;
    instructions_.push_back({
      .code    = code,
      .kind    = kind,
      .result  = result,
      .left    = left,
      .right   = right,
      .literal = literal,
    });
    return result;
  }

  std::vector<instruction> instructions_ {};
  std::uint32_t            next_id_ {1U};
  std::uint32_t            argument_member_ {bespoke_argument_member};
};

} // namespace detail

export template<class Type>
concept traced_type = scalar<Type> || std::same_as<Type, bool>;

export template<traced_type Type>
class value;

export template<class Literal, class Type>
concept literal_for =
  std::is_arithmetic_v<Literal> &&
  !std::same_as<Literal, bool> &&
  std::same_as<std::common_type_t<Type, Literal>, Type>;

export template<class Operand, class Type>
concept operand_for =
  std::same_as<Operand, value<Type>> || literal_for<Operand, Type>;

template<scalar Type, class Left, class Right>
constexpr
auto
combine(operation code, const Left& left, const Right& right) -> value<Type>;

export template<traced_type Type>
class value
{
public:
  constexpr value(detail::recorder& owner, std::uint32_t result)
  : recorder_ {owner}, id_ {result}
  {}

  constexpr value(const value&) = default;

  constexpr
  auto
  operator =(const value& other) -> value&
  {
    id_ = other.id_;
    return *this;
  }

  [[nodiscard]]
  constexpr
  auto
  id() const noexcept -> std::uint32_t
  { return id_; }

  [[nodiscard]]
  constexpr
  auto
  target() const noexcept -> detail::recorder&
  { return recorder_; }

  explicit
  operator bool() const = delete(
    "a GPU value has no host truth value; branches arrive in the future");

  explicit constexpr
  operator value<std::uint32_t>() const
    requires std::same_as<Type, std::uint64_t>;

  template<operand_for<Type> Right>
    requires scalar<Type>
  constexpr
  auto
  operator +=(const Right& right) -> value&
  {
    *this = combine<Type>(operation::add, *this, right);
    return *this;
  }

  template<operand_for<Type> Right>
    requires scalar<Type>
  constexpr
  auto
  operator -=(const Right& right) -> value&
  {
    *this = combine<Type>(operation::subtract, *this, right);
    return *this;
  }

  template<operand_for<Type> Right>
    requires scalar<Type>
  constexpr
  auto
  operator *=(const Right& right) -> value&
  {
    *this = combine<Type>(operation::multiply, *this, right);
    return *this;
  }

  template<operand_for<Type> Right>
    requires scalar<Type>
  constexpr
  auto
  operator /=(const Right& right) -> value&
  {
    *this = combine<Type>(operation::divide, *this, right);
    return *this;
  }

private:
  detail::recorder& recorder_;
  std::uint32_t     id_;
};

inline
void
trace_error([[maybe_unused]] std::string_view reason)
{}

template<class Target, std::integral Literal>
constexpr
auto
exact_in_floating_point(Literal literal) -> bool
{
  const auto magnitude = [ & ] -> std::uint64_t {
    if constexpr (std::signed_integral<Literal>)
    {
      if (literal < 0)
      {
        return std::uint64_t {} - static_cast<std::uint64_t>(literal);
      }
    }
    return static_cast<std::uint64_t>(literal);
  }();
  return magnitude == 0ULL ||
         std::bit_width(magnitude) - std::countr_zero(magnitude) <=
           std::numeric_limits<Target>::digits;
}

template<class Type, class Literal>
constexpr
auto
to_scalar(Literal literal) -> Type
{
  if constexpr (std::unsigned_integral<Type> && std::signed_integral<Literal>)
  {
    if (literal < 0)
    {
      trace_error("negative literal for unsigned fiat value");
    }
  }
  if constexpr (std::integral<Type> && std::integral<Literal>)
  {
    if (!std::in_range<Type>(literal))
    {
      trace_error("literal does not fit the element_type");
    }
  }
  if constexpr (
    (std::same_as<Type, float> || std::same_as<Type, double>) &&
    std::integral<Literal>)
  {
    if (!exact_in_floating_point<Type>(literal))
    {
      trace_error(
        "integer literal loses precision as floating-point fiat scalar");
    }
  }
  if constexpr (std::same_as<Type, Literal>) { return literal; }
  else
  {
    return static_cast<Type>(literal);
  }
}

template<class Type, class Operand>
constexpr
auto
operand_id(detail::recorder& target, const Operand& operand) -> std::uint32_t
{
  if constexpr (std::same_as<Operand, value<Type>>) { return operand.id(); }
  else if constexpr (sizeof(Type) == sizeof(std::uint64_t))
  {
    return target.emit_constant(
      kind_of<Type>, std::bit_cast<std::uint64_t>(to_scalar<Type>(operand)));
  }
  else
  {
    return target.emit_constant(
      kind_of<Type>, std::bit_cast<std::uint32_t>(to_scalar<Type>(operand)));
  }
}

template<traced_type Type>
constexpr
value<Type>::
operator value<std::uint32_t>() const
  requires std::same_as<Type, std::uint64_t>
{
  return value<std::uint32_t> {
    recorder_,
    recorder_.emit_unary(operation::convert_unsigned, scalar_kind::uint32, id_),
  };
}

template<scalar Type, class Left, class Right>
constexpr
auto
combine(operation code, const Left& left, const Right& right) -> value<Type>
{
  detail::recorder& target = [ & ] -> detail::recorder& {
    if constexpr (std::same_as<Left, value<Type>>) { return left.target(); }
    else
    {
      return right.target();
    }
  }();
  const std::uint32_t left_id  = operand_id<Type>(target, left);
  const std::uint32_t right_id = operand_id<Type>(target, right);
  return value<Type> {
    target,
    target.emit_binary(code, kind_of<Type>, left_id, right_id),
  };
}

export
template<scalar Type, operand_for<Type> Right>
constexpr auto
operator +(const value<Type>& left, const Right& right) -> value<Type>
{ return combine<Type>(operation::add, left, right); }

export
template<scalar Type, literal_for<Type> Left>
constexpr auto
operator +(const Left& left, const value<Type>& right) -> value<Type>
{ return combine<Type>(operation::add, left, right); }

export
template<scalar Type, operand_for<Type> Right>
constexpr auto
operator -(const value<Type>& left, const Right& right) -> value<Type>
{ return combine<Type>(operation::subtract, left, right); }

export
template<scalar Type, literal_for<Type> Left>
constexpr auto
operator -(const Left& left, const value<Type>& right) -> value<Type>
{ return combine<Type>(operation::subtract, left, right); }

export
template<scalar Type, operand_for<Type> Right>
constexpr auto
operator *(const value<Type>& left, const Right& right) -> value<Type>
{ return combine<Type>(operation::multiply, left, right); }

export
template<scalar Type, literal_for<Type> Left>
constexpr auto
operator *(const Left& left, const value<Type>& right) -> value<Type>
{ return combine<Type>(operation::multiply, left, right); }

export
template<scalar Type, operand_for<Type> Right>
constexpr auto
operator /(const value<Type>& left, const Right& right) -> value<Type>
{ return combine<Type>(operation::divide, left, right); }

export
template<scalar Type, literal_for<Type> Left>
constexpr auto
operator /(const Left& left, const value<Type>& right) -> value<Type>
{ return combine<Type>(operation::divide, left, right); }

export
template<unsigned_scalar Type, operand_for<Type> Right>
constexpr auto
operator >>(const value<Type>& left, const Right& right) -> value<Type>
{ return combine<Type>(operation::shift_right, left, right); }

export
template<unsigned_scalar Type, literal_for<Type> Left>
constexpr auto
operator >>(const Left& left, const value<Type>& right) -> value<Type>
{ return combine<Type>(operation::shift_right, left, right); }

export constexpr
auto
operator >>(const value<std::uint64_t>& left, const value<std::uint32_t>& right)
  -> value<std::uint64_t>
{
  detail::recorder& target = left.target();
  return value<std::uint64_t> {
    target,
    target.emit_binary(
      operation::shift_right, scalar_kind::uint64, left.id(), right.id()),
  };
}

export
template<unsigned_scalar Type, operand_for<Type> Right>
constexpr auto
operator &(const value<Type>& left, const Right& right) -> value<Type>
{ return combine<Type>(operation::bitwise_and, left, right); }

export
template<unsigned_scalar Type, literal_for<Type> Left>
constexpr auto
operator &(const Left& left, const value<Type>& right) -> value<Type>
{ return combine<Type>(operation::bitwise_and, left, right); }

export
template<scalar Type>
  requires (!unsigned_scalar<Type>)
constexpr auto
operator -(const value<Type>& operand) -> value<Type>
{
  detail::recorder& target = operand.target();
  return value<Type> {
    target,
    target.emit_unary(operation::negate, kind_of<Type>, operand.id()),
  };
}

export
template<scalar Type>
  requires (!unsigned_scalar<Type>)
constexpr auto
abs(const value<Type>& operand) -> value<Type>
{
  detail::recorder& target = operand.target();
  return value<Type> {
    target,
    target.emit_unary(operation::abs, kind_of<Type>, operand.id()),
  };
}

export
template<unsigned_scalar Type>
auto
abs(const value<Type>&) -> value<Type> = delete(
  "abs on an unsigned scalar has no SPIR-V GLSL.std.450 opcode; unsigned abs "
  "is the identity - pass the value through");

export
template<scalar Type, operand_for<Type> Right>
constexpr auto
min(const value<Type>& left, const Right& right) -> value<Type>
{ return combine<Type>(operation::minimum, left, right); }

export
template<scalar Type, literal_for<Type> Left>
constexpr auto
min(const Left& left, const value<Type>& right) -> value<Type>
{ return combine<Type>(operation::minimum, left, right); }

export
template<scalar Type, operand_for<Type> Right>
constexpr auto
max(const value<Type>& left, const Right& right) -> value<Type>
{ return combine<Type>(operation::maximum, left, right); }

export
template<scalar Type, literal_for<Type> Left>
constexpr auto
max(const Left& left, const value<Type>& right) -> value<Type>
{ return combine<Type>(operation::maximum, left, right); }

template<scalar Type, class Right>
constexpr
auto
compare(comparison relation, const value<Type>& left, const Right& right)
  -> value<bool>
{
  auto&      target   = left.target();
  const auto right_id = operand_id<Type>(target, right);
  return value<bool> {
    target,
    target.emit_compare(relation, kind_of<Type>, left.id(), right_id),
  };
}

export
template<scalar Type, operand_for<Type> Right>
constexpr auto
operator >(const value<Type>& left, const Right& right) -> value<bool>
{ return compare(comparison::greater, left, right); }

export
template<scalar Type, operand_for<Type> Right>
constexpr auto
operator >=(const value<Type>& left, const Right& right) -> value<bool>
{ return compare(comparison::greater_equal, left, right); }

export
template<scalar Type, operand_for<Type> Right>
constexpr auto
operator <(const value<Type>& left, const Right& right) -> value<bool>
{ return compare(comparison::less, left, right); }

export
template<scalar Type, operand_for<Type> Right>
constexpr auto
operator <=(const value<Type>& left, const Right& right) -> value<bool>
{ return compare(comparison::less_equal, left, right); }

export
template<scalar Type, operand_for<Type> Right>
constexpr auto
operator ==(const value<Type>& left, const Right& right) -> value<bool>
{ return compare(comparison::equal, left, right); }

export
template<scalar Type, operand_for<Type> Right>
constexpr auto
operator !=(const value<Type>& left, const Right& right) -> value<bool>
{ return compare(comparison::not_equal, left, right); }

export
template<scalar Type, literal_for<Type> Left>
constexpr auto
operator >(const Left& left, const value<Type>& right) -> value<bool>
{ return compare(comparison::less, right, left); }

export
template<scalar Type, literal_for<Type> Left>
constexpr auto
operator >=(const Left& left, const value<Type>& right) -> value<bool>
{ return compare(comparison::less_equal, right, left); }

export
template<scalar Type, literal_for<Type> Left>
constexpr auto
operator <(const Left& left, const value<Type>& right) -> value<bool>
{ return compare(comparison::greater, right, left); }

export
template<scalar Type, literal_for<Type> Left>
constexpr auto
operator <=(const Left& left, const value<Type>& right) -> value<bool>
{ return compare(comparison::greater_equal, right, left); }

export
template<scalar Type, literal_for<Type> Left>
constexpr auto
operator ==(const Left& left, const value<Type>& right) -> value<bool>
{ return compare(comparison::equal, right, left); }

export
template<scalar Type, literal_for<Type> Left>
constexpr auto
operator !=(const Left& left, const value<Type>& right) -> value<bool>
{ return compare(comparison::not_equal, right, left); }

template<scalar Type, class IfTrue, class IfFalse>
constexpr
auto
choose(
  const value<bool>& condition, const IfTrue& if_true, const IfFalse& if_false)
  -> value<Type>
{
  auto&      target   = condition.target();
  const auto true_id  = operand_id<Type>(target, if_true);
  const auto false_id = operand_id<Type>(target, if_false);
  return value<Type> {
    target,
    target.emit_select(kind_of<Type>, condition.id(), true_id, false_id),
  };
}

export
template<scalar Type, operand_for<Type> IfFalse>
constexpr auto
select(
  const value<bool>& condition,
  const value<Type>& if_true,
  const IfFalse&     if_false) -> value<Type>
{ return choose<Type>(condition, if_true, if_false); }

export
template<scalar Type, literal_for<Type> IfTrue>
constexpr auto
select(
  const value<bool>& condition,
  const IfTrue&      if_true,
  const value<Type>& if_false) -> value<Type>
{ return choose<Type>(condition, if_true, if_false); }

export
template<unsigned_scalar Type>
auto
operator -(const value<Type>&) -> value<Type> = delete(
  "unary minus on an unsigned scalar has no SPIR-V opcode; subtract from 0 "
  "instead");

} // namespace fiat
