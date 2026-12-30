export module fiat:emit;

import std;
import :spirv;
import :trace;

namespace fiat
{

export inline constexpr std::string_view operation_symbol {"fiat_operation"};
export inline constexpr std::string_view combine_symbol {"fiat_combine"};
export inline constexpr std::string_view epilogue_symbol {"fiat_epilogue"};
export inline constexpr std::string_view key_symbol {"fiat_key"};
export inline constexpr std::string_view predicate_symbol {"fiat_predicate"};

template<class Operation>
struct arguments_of
{
  using type = std::tuple<>;
};

template<class Operation>
  requires requires { typename Operation::argument_tuple; }
struct arguments_of<Operation>
{
  using type = typename Operation::argument_tuple;
};

export template<class Operation, class Element, class... Arguments>
concept traceable_call =
  scalar<Element> &&
  std::is_empty_v<Operation> &&
  std::default_initializable<Operation> &&
  (std::same_as<Arguments, Element> && ...) &&
  std::invocable<Operation, value<Element>&, const value<Arguments>&...> &&
  (std::same_as<
     std::invoke_result_t<Operation, value<Element>&, const value<Arguments>&...>,
     value<Element>
   > ||
    std::is_void_v<
      std::invoke_result_t<Operation, value<Element>&, const value<Arguments>&...>
    >);

template<class Operation, class Element, class Arguments>
inline constexpr bool traceable_arguments {false};

template<class Operation, class Element, class... Arguments>
inline constexpr bool
  traceable_arguments<Operation, Element, std::tuple<Arguments...>> =
    traceable_call<Operation, Element, Arguments...>;

export template<class Operation, class Element>
concept traceable =
  scalar<Element> &&
  traceable_arguments<Operation, Element, typename arguments_of<Operation>::type>;

export template<class Operation, class Element, class Uniform, class... Arguments>
concept uniform_traceable_call =
  scalar<Element> &&
  scalar<Uniform> &&
  std::same_as<Uniform, Element> &&
  std::is_empty_v<Operation> &&
  std::default_initializable<Operation> &&
  (std::same_as<Arguments, Element> && ...) &&
  std::invocable<
    Operation,
    value<Element>&,
    const value<Uniform>&,
    const value<Arguments>&...
  > &&
  (std::same_as<
     std::invoke_result_t<
       Operation,
       value<Element>&,
       const value<Uniform>&,
       const value<Arguments>&...
     >,
     value<Element>
   > ||
    std::is_void_v<std::invoke_result_t<
      Operation,
      value<Element>&,
      const value<Uniform>&,
      const value<Arguments>&...
    >>);

template<class Operation, class Element, class Uniform, class Arguments>
inline constexpr bool uniform_traceable_arguments {false};

template<class Operation, class Element, class Uniform, class... Arguments>
inline constexpr bool uniform_traceable_arguments<
  Operation,
  Element,
  Uniform,
  std::tuple<Arguments...>
> = uniform_traceable_call<Operation, Element, Uniform, Arguments...>;

export template<class Operation, class Element, class Uniform>
concept uniform_traceable =
  scalar<Element> &&
  scalar<Uniform> &&
  std::same_as<Uniform, Element> &&
  requires { typename Operation::uniform_type; } &&
  std::same_as<typename Operation::uniform_type, Uniform> &&
  uniform_traceable_arguments<
    Operation,
    Element,
    Uniform,
    typename arguments_of<Operation>::type
  >;

template<scalar Element, std::size_t>
using zip_input_value = value<Element>;

template<class Operation, class Element, class Inputs, class Arguments>
inline constexpr bool zip_traceable_arguments {false};

template<
  class Operation,
  class Element,
  std::size_t... Inputs,
  class... Arguments
>
  requires (
    std::is_empty_v<Operation> &&
    std::default_initializable<Operation> &&
    (std::same_as<Arguments, Element> && ...) &&
    requires(
      const zip_input_value<Element, Inputs>&... inputs,
      const value<Arguments>&... arguments) {
      { Operation {}(inputs..., arguments...) } -> std::same_as<value<Element>>;
    })
inline constexpr bool zip_traceable_arguments<
  Operation,
  Element,
  std::index_sequence<Inputs...>,
  std::tuple<Arguments...>
> {true};

export template<class Bound, class Element>
concept zip_traceable =
  scalar<Element> &&
  requires {
    typename Bound::callable;
    Bound::input_count;
  } &&
  Bound::input_count >= 2UZ &&
  zip_traceable_arguments<
    typename Bound::callable,
    Element,
    std::make_index_sequence<Bound::input_count>,
    typename arguments_of<Bound>::type
  >;

export template<class Predicate, class Element, class... Arguments>
concept traceable_predicate_call =
  scalar<Element> &&
  std::is_empty_v<Predicate> &&
  std::default_initializable<Predicate> &&
  (std::same_as<Arguments, Element> && ...) &&
  std::same_as<
    std::invoke_result_t<
      Predicate,
      const value<Element>&,
      const value<Arguments>&...
    >,
    value<bool>
  >;

template<class Predicate, class Element, class Arguments>
inline constexpr bool predicate_arguments {false};

template<class Predicate, class Element, class... Arguments>
inline constexpr bool
  predicate_arguments<Predicate, Element, std::tuple<Arguments...>> =
    traceable_predicate_call<Predicate, Element, Arguments...>;

export template<class Predicate, class Element>
concept traceable_predicate =
  scalar<Element> &&
  predicate_arguments<Predicate, Element, typename arguments_of<Predicate>::type>;

export template<class Key, class Element, class... Arguments>
concept traceable_key_call =
  unsigned_scalar<Element> &&
  std::is_empty_v<Key> &&
  std::default_initializable<Key> &&
  ((std::same_as<Arguments, Element> ||
     std::same_as<Arguments, std::uint32_t>) &&
    ...) &&
  std::invocable<Key, const value<Element>&, const value<Arguments>&...> &&
  std::same_as<
    std::invoke_result_t<Key, const value<Element>&, const value<Arguments>&...>,
    value<std::uint32_t>
  >;

template<class Key, class Element, class Arguments>
inline constexpr bool key_arguments {false};

template<class Key, class Element, class... Arguments>
inline constexpr bool key_arguments<Key, Element, std::tuple<Arguments...>> =
  traceable_key_call<Key, Element, Arguments...>;

export template<class Key, class Element>
concept traceable_key =
  unsigned_scalar<Element> &&
  key_arguments<Key, Element, typename arguments_of<Key>::type>;

export template<class Operation, class Element>
concept combinable =
  scalar<Element> &&
  std::is_empty_v<Operation> &&
  std::default_initializable<Operation> &&
  std::invocable<Operation, value<Element>, value<Element>> &&
  std::same_as<
    std::invoke_result_t<Operation, value<Element>, value<Element>>,
    value<Element>
  >;

namespace detail
{

template<class... Arguments>
consteval
auto
argument_offsets() -> std::array<std::size_t, sizeof...(Arguments)>
{
  constexpr std::array<std::size_t, sizeof...(Arguments)> widths {
    word_count_of<Arguments>...,
  };
  std::array<std::size_t, sizeof...(Arguments)> offsets {};
  std::exclusive_scan(widths.begin(), widths.end(), offsets.begin(), 0UZ);
  return offsets;
}

} // namespace detail

template<
  class Operation,
  std::size_t FirstSlot,
  scalar      Element,
  class... Arguments,
  std::size_t... Indices
>
constexpr
void
trace_call(
  [[maybe_unused]] detail::recorder& target,
  value<Element>&                    parameter,
  std::type_identity<std::tuple<Arguments...>>,
  std::index_sequence<Indices...>)
{
  [[maybe_unused]]
  constexpr auto offsets = detail::argument_offsets<Arguments...>();
  [[maybe_unused]]
  const std::tuple<value<Arguments>...> arguments {
    value<Arguments> {
      target,
      target.emit_argument(
        kind_of<Arguments>, std::uint32_t {FirstSlot + offsets[ Indices ]}),
    }...,
  };
  if constexpr (
    std::is_void_v<
      std::invoke_result_t<Operation, value<Element>&, const value<Arguments>&...>
    >)
  {
    Operation {}(parameter, std::get<Indices>(arguments)...);
  }
  else
  {
    parameter = Operation {}(parameter, std::get<Indices>(arguments)...);
  }
}

template<
  class Operation,
  scalar Element,
  scalar Uniform,
  class... Arguments,
  std::size_t... Slots
>
constexpr
void
trace_uniform_call(
  [[maybe_unused]] detail::recorder& target,
  value<Element>&                    parameter,
  const value<Uniform>&              uniform,
  [[maybe_unused]] std::type_identity<std::tuple<Arguments...>>,
  std::index_sequence<Slots...>)
{
  [[maybe_unused]]
  constexpr auto offsets = detail::argument_offsets<Arguments...>();
  [[maybe_unused]]
  const std::tuple<value<Arguments>...> arguments {
    value<Arguments> {
      target,
      target.emit_argument(kind_of<Arguments>, std::uint32_t {offsets[ Slots ]}),
    }...,
  };

  if constexpr (
    std::is_void_v<std::invoke_result_t<
      Operation,
      value<Element>&,
      const value<Uniform>&,
      const value<Arguments>&...
    >>)
  {
    Operation {}(parameter, uniform, std::get<Slots>(arguments)...);
  }
  else
  {
    parameter = Operation {}(parameter, uniform, std::get<Slots>(arguments)...);
  }
}

template<
  class Predicate,
  std::size_t FirstSlot,
  scalar      Element,
  class... Arguments,
  std::size_t... Indices
>
constexpr
auto
trace_predicate_call(
  [[maybe_unused]] detail::recorder& target,
  const value<Element>&              parameter,
  std::type_identity<std::tuple<Arguments...>>,
  std::index_sequence<Indices...>) -> value<bool>
{
  [[maybe_unused]]
  constexpr auto offsets = detail::argument_offsets<Arguments...>();
  [[maybe_unused]]
  const std::tuple<value<Arguments>...> arguments {
    value<Arguments> {
      target,
      target.emit_argument(
        kind_of<Arguments>, std::uint32_t {FirstSlot + offsets[ Indices ]}),
    }...,
  };
  return Predicate {}(parameter, std::get<Indices>(arguments)...);
}

template<
  scalar Element,
  class Predicate,
  std::size_t   FirstSlot,
  std::uint32_t ArgumentMember
>
  requires traceable_predicate<Predicate, Element>
constexpr
auto
trace_predicate() -> std::vector<instruction>
{
  using argument_tuple = typename arguments_of<Predicate>::type;

  detail::recorder     target {ArgumentMember};
  const value<Element> parameter {
    target, target.emit_parameter(kind_of<Element>)
  };
  const value<bool> kept = trace_predicate_call<Predicate, FirstSlot>(
    target,
    parameter,
    std::type_identity<argument_tuple> {},
    std::make_index_sequence<std::tuple_size_v<argument_tuple>> {});
  target.emit_result(kind_of<Element>, kept.id());
  return std::move(target).instructions();
}

namespace detail
{

template<scalar Element, class Operation>
  requires traceable<Operation, Element>
constexpr
auto
trace() -> std::vector<instruction>
{
  using argument_tuple = typename arguments_of<Operation>::type;

  recorder       target {};
  value<Element> parameter {target, target.emit_parameter(kind_of<Element>)};
  trace_call<Operation, 0UZ>(
    target,
    parameter,
    std::type_identity<argument_tuple> {},
    std::make_index_sequence<std::tuple_size_v<argument_tuple>> {});
  target.emit_result(kind_of<Element>, parameter.id());
  return std::move(target).instructions();
}

template<
  scalar Element,
  class Operation,
  std::size_t   FirstSlot,
  std::uint32_t ArgumentMember = bespoke_argument_member
>
  requires traceable<Operation, Element>
constexpr
auto
trace_from_slot() -> std::vector<instruction>
{
  using argument_tuple = typename arguments_of<Operation>::type;

  recorder       target {ArgumentMember};
  value<Element> parameter {target, target.emit_parameter(kind_of<Element>)};
  trace_call<Operation, FirstSlot>(
    target,
    parameter,
    std::type_identity<argument_tuple> {},
    std::make_index_sequence<std::tuple_size_v<argument_tuple>> {});
  target.emit_result(kind_of<Element>, parameter.id());
  return std::move(target).instructions();
}

template<scalar Element, class Combine>
  requires combinable<Combine, Element>
constexpr
auto
trace_binary() -> std::vector<instruction>
{
  recorder             target {};
  value<Element>       left {target, target.emit_parameter(kind_of<Element>)};
  value<Element>       right {target, target.emit_parameter(kind_of<Element>)};
  const value<Element> merged = Combine {}(left, right);
  target.emit_result(kind_of<Element>, merged.id());
  return std::move(target).instructions();
}

template<
  scalar Element,
  scalar Uniform,
  class Operation,
  std::uint32_t ArgumentMember = uniform_argument_member
>
  requires uniform_traceable<Operation, Element, Uniform>
constexpr
auto
trace_with_uniform() -> std::vector<instruction>
{
  using argument_tuple = typename arguments_of<Operation>::type;

  recorder       target {ArgumentMember};
  value<Element> parameter {target, target.emit_parameter(kind_of<Element>)};
  value<Uniform> uniform {
    target, target.emit_uniform(kind_of<Uniform>, uniform_port_member)
  };
  trace_uniform_call<Operation>(
    target,
    parameter,
    uniform,
    std::type_identity<argument_tuple> {},
    std::make_index_sequence<std::tuple_size_v<argument_tuple>> {});
  target.emit_result(kind_of<Element>, parameter.id());
  return std::move(target).instructions();
}

template<
  class Operation,
  std::size_t FirstSlot,
  scalar      Element,
  class... Arguments,
  std::size_t... Inputs,
  std::size_t... Indices
>
constexpr
auto
trace_zip_call(
  recorder& target,
  std::index_sequence<Inputs...>,
  std::type_identity<std::tuple<Arguments...>>,
  std::index_sequence<Indices...>) -> value<Element>
{
  const std::tuple<zip_input_value<Element, Inputs>...> inputs {
    zip_input_value<Element, Inputs> {
      target, target.emit_parameter(kind_of<Element>)
    }...,
  };
  [[maybe_unused]]
  constexpr auto offsets = argument_offsets<Arguments...>();
  [[maybe_unused]]
  const std::tuple<value<Arguments>...> arguments {
    value<Arguments> {
      target,
      target.emit_argument(
        kind_of<Arguments>, std::uint32_t {FirstSlot + offsets[ Indices ]}),
    }...,
  };
  return Operation {}(
    std::get<Inputs>(inputs)..., std::get<Indices>(arguments)...);
}

template<
  scalar Element,
  class Bound,
  std::size_t   FirstSlot,
  std::uint32_t ArgumentMember
>
  requires zip_traceable<Bound, Element>
constexpr
auto
trace_zip() -> std::vector<instruction>
{
  using argument_tuple = typename arguments_of<Bound>::type;

  recorder             target {ArgumentMember};
  const value<Element> result = trace_zip_call<
    typename Bound::callable,
    FirstSlot,
    Element
  >(target,
    std::make_index_sequence<Bound::input_count> {},
    std::type_identity<argument_tuple> {},
    std::make_index_sequence<std::tuple_size_v<argument_tuple>> {});
  target.emit_result(kind_of<Element>, result.id());
  return std::move(target).instructions();
}

template<
  class Key,
  std::size_t     FirstSlot,
  unsigned_scalar Element,
  class... Arguments,
  std::size_t... Indices
>
constexpr
auto
trace_key_call(
  [[maybe_unused]] recorder& target,
  const value<Element>&      parameter,
  std::type_identity<std::tuple<Arguments...>>,
  std::index_sequence<Indices...>) -> value<std::uint32_t>
{
  [[maybe_unused]]
  constexpr auto offsets = argument_offsets<Arguments...>();
  [[maybe_unused]]
  const std::tuple<value<Arguments>...> arguments {
    value<Arguments> {
      target,
      target.emit_argument(
        kind_of<Arguments>, std::uint32_t {FirstSlot + offsets[ Indices ]}),
    }...,
  };
  return Key {}(parameter, std::get<Indices>(arguments)...);
}

template<
  unsigned_scalar Element,
  class Key,
  std::size_t   FirstSlot,
  std::uint32_t ArgumentMember
>
  requires traceable_key<Key, Element>
constexpr
auto
trace_key() -> std::vector<instruction>
{
  using argument_tuple = typename arguments_of<Key>::type;

  recorder             target {ArgumentMember};
  const value<Element> parameter {
    target, target.emit_parameter(kind_of<Element>)
  };
  const value<std::uint32_t> bucket = trace_key_call<Key, FirstSlot>(
    target,
    parameter,
    std::type_identity<argument_tuple> {},
    std::make_index_sequence<std::tuple_size_v<argument_tuple>> {});
  target.emit_result(scalar_kind::uint32, bucket.id());
  return std::move(target).instructions();
}

export constexpr
auto
opcode_for(operation code, scalar_kind kind) -> spirv::opcode
{
  const auto properties = properties_of(kind);
  switch (code)
  {
  case operation::add :
    return properties.floating ? spirv::opcode::fadd : spirv::opcode::iadd;
  case operation::subtract :
    return properties.floating ? spirv::opcode::fsub : spirv::opcode::isub;
  case operation::multiply :
    return properties.floating ? spirv::opcode::fmul : spirv::opcode::imul;
  case operation::divide :
  {
    if (properties.floating) { return spirv::opcode::fdiv; }
    return properties.signed_integer ? spirv::opcode::sdiv : spirv::opcode::udiv;
  }
  case operation::shift_right : return spirv::opcode::shift_right_logical;
  case operation::bitwise_and : return spirv::opcode::bitwise_and;
  case operation::negate :
    return properties.floating ? spirv::opcode::fnegate : spirv::opcode::snegate;
  case operation::minimum          :
  case operation::maximum          :
  case operation::abs              :
  case operation::compare          :
  case operation::select           :
  case operation::parameter        :
  case operation::constant         :
  case operation::result           :
  case operation::argument_address :
  case operation::argument_load    :
  case operation::argument_pack    :
  case operation::argument_cast    :
  case operation::uniform_load     :
  case operation::convert_unsigned : break;
  }
  std::unreachable();
}

} // namespace detail

constexpr
auto
comparison_opcode(std::uint32_t relation, scalar_kind kind) -> spirv::opcode
{
  using enum spirv::opcode;
  constexpr std::array opcodes {
    std::array {ford_greater_than, sgreater_than, ugreater_than},
    std::array {ford_greater_equal, sgreater_than_equal, ugreater_than_equal},
    std::array {ford_less_than, sless_than, uless_than},
    std::array {ford_less_equal, sless_than_equal, uless_than_equal},
    std::array {ford_equal, iequal, iequal},
    std::array {funord_not_equal, inot_equal, inot_equal},
  };
  const auto        properties = properties_of(kind);
  const std::size_t category =
    properties.floating ? 0UZ : (properties.signed_integer ? 1UZ : 2UZ);
  return opcodes[ relation ][ category ];
}

struct function_layout
{
  std::uint32_t type {};
  std::uint32_t return_type {};
  std::uint32_t function_type {};
  std::uint32_t function {};
  std::uint32_t offset {};
  scalar_kind   element {};
  std::uint32_t uint_type {};
  std::uint32_t uint_2_type {};
  std::uint32_t uint_pointer {};
  std::uint32_t push {};
  std::uint32_t element_pointer {};
  std::uint32_t push_element_pointer {};
  std::uint32_t ulong_type {};
  std::uint32_t glsl_std_450 {};
  std::uint32_t bool_type {};
};

constexpr
auto
constant_type(const function_layout& layout, scalar_kind kind) -> std::uint32_t
{ return kind == layout.element ? layout.type : layout.uint_type; }

constexpr
auto
module_id(const function_layout& layout, std::uint32_t trace_id)
  -> std::uint32_t
{ return trace_id + layout.offset; }

constexpr
auto
label_id(
  const function_layout& layout, std::span<const instruction> instructions)
  -> std::uint32_t
{
  return module_id(
           layout,
           std::ranges::max(
             instructions | std::views::transform(&instruction::result))) +
         1U;
}

constexpr
void
emit_constants(
  spirv::writer&               out,
  const function_layout&       layout,
  std::span<const instruction> instructions)
{
  for (const instruction& item : instructions)
  {
    if (item.code == operation::constant)
    {
      if (properties_of(item.kind).words == 2UZ)
      {
        const auto low  = static_cast<std::uint32_t>(item.literal);
        const auto high = static_cast<std::uint32_t>(item.literal >> 32U);
        out.emit(
          spirv::opcode::constant,
          {
            constant_type(layout, item.kind),
            module_id(layout, item.result),
            low,
            high,
          });
      }
      else
      {
        out.emit(
          spirv::opcode::constant,
          {
            constant_type(layout, item.kind),
            module_id(layout, item.result),
            static_cast<std::uint32_t>(item.literal),
          });
      }
    }
  }
}

constexpr
void
emit_definition(
  spirv::writer&               out,
  const function_layout&       layout,
  std::span<const instruction> instructions)
{
  out.emit(
    spirv::opcode::function,
    {
      layout.return_type,
      layout.function,
      std::to_underlying(spirv::function_control::inlined),
      layout.function_type,
    });
  const auto is_parameter = [](const instruction& item) -> bool {
    return item.code == operation::parameter;
  };
  for (const auto& item : instructions | std::views::take_while(is_parameter))
  {
    out.emit(
      spirv::opcode::function_parameter,
      {layout.type, module_id(layout, item.result)});
  }
  out.emit(spirv::opcode::label, {label_id(layout, instructions)});

  for (const auto& item : instructions)
  {
    switch (item.code)
    {
    case operation::parameter   :
    case operation::constant    : break;
    case operation::add         :
    case operation::subtract    :
    case operation::multiply    :
    case operation::divide      :
    case operation::shift_right :
    case operation::bitwise_and :
    {
      out.emit(
        detail::opcode_for(item.code, item.kind),
        {
          constant_type(layout, item.kind),
          module_id(layout, item.result),
          module_id(layout, item.left),
          module_id(layout, item.right),
        });
      break;
    }
    case operation::negate :
    {
      out.emit(
        detail::opcode_for(item.code, item.kind),
        {
          constant_type(layout, item.kind),
          module_id(layout, item.result),
          module_id(layout, item.left),
        });
      break;
    }
    case operation::minimum :
    {
      const auto properties = properties_of(item.kind);
      const auto instruction =
        properties.floating ? spirv::glsl_std_450::fmin
        : properties.signed_integer
          ? spirv::glsl_std_450::smin
          : spirv::glsl_std_450::umin;
      out.emit(
        spirv::opcode::ext_inst,
        {
          constant_type(layout, item.kind),
          module_id(layout, item.result),
          layout.glsl_std_450,
          std::to_underlying(instruction),
          module_id(layout, item.left),
          module_id(layout, item.right),
        });
      break;
    }
    case operation::maximum :
    {
      const auto properties = properties_of(item.kind);
      const auto instruction =
        properties.floating ? spirv::glsl_std_450::fmax
        : properties.signed_integer
          ? spirv::glsl_std_450::smax
          : spirv::glsl_std_450::umax;
      out.emit(
        spirv::opcode::ext_inst,
        {
          constant_type(layout, item.kind),
          module_id(layout, item.result),
          layout.glsl_std_450,
          std::to_underlying(instruction),
          module_id(layout, item.left),
          module_id(layout, item.right),
        });
      break;
    }
    case operation::abs :
    {
      const auto instruction =
        properties_of(item.kind).floating
          ? spirv::glsl_std_450::fabs
          : spirv::glsl_std_450::sabs;
      out.emit(
        spirv::opcode::ext_inst,
        {
          constant_type(layout, item.kind),
          module_id(layout, item.result),
          layout.glsl_std_450,
          std::to_underlying(instruction),
          module_id(layout, item.left),
        });
      break;
    }
    case operation::compare :
    {
      out.emit(
        comparison_opcode(static_cast<std::uint32_t>(item.literal), item.kind),
        {
          layout.bool_type,
          module_id(layout, item.result),
          module_id(layout, item.left),
          module_id(layout, item.right),
        });
      break;
    }
    case operation::select :
    {
      out.emit(
        spirv::opcode::select,
        {
          constant_type(layout, item.kind),
          module_id(layout, item.result),
          module_id(layout, static_cast<std::uint32_t>(item.literal)),
          module_id(layout, item.left),
          module_id(layout, item.right),
        });
      break;
    }
    case operation::result :
    {
      out.emit(spirv::opcode::return_value, {module_id(layout, item.left)});
      break;
    }
    case operation::argument_address :
    {
      out.emit(
        spirv::opcode::access_chain,
        {
          layout.uint_pointer,
          module_id(layout, item.result),
          layout.push,
          module_id(layout, item.left),
          module_id(layout, item.right),
        });
      break;
    }
    case operation::argument_load :
    {
      out.emit(
        spirv::opcode::load,
        {
          layout.uint_type,
          module_id(layout, item.result),
          module_id(layout, item.left),
        });
      break;
    }
    case operation::argument_pack :
    {
      out.emit(
        spirv::opcode::composite_construct,
        {
          layout.uint_2_type,
          module_id(layout, item.result),
          module_id(layout, item.left),
          module_id(layout, item.right),
        });
      break;
    }
    case operation::argument_cast :
    {
      out.emit(
        spirv::opcode::bitcast,
        {
          constant_type(layout, item.kind),
          module_id(layout, item.result),
          module_id(layout, item.left),
        });
      break;
    }
    case operation::uniform_load :
    {
      const auto member         = module_id(layout, item.left);
      const auto base           = item.result - 2U;
      const auto member_pointer = module_id(layout, base);
      const auto pointer        = module_id(layout, base + 1U);
      out.emit(
        spirv::opcode::access_chain,
        {
          layout.push_element_pointer,
          member_pointer,
          layout.push,
          member,
        });
      out.emit(
        spirv::opcode::load,
        {
          layout.element_pointer,
          pointer,
          member_pointer,
        });
      out.emit(
        spirv::opcode::load,
        {
          layout.type,
          module_id(layout, item.result),
          pointer,
          spirv::memory_access_aligned,
          static_cast<std::uint32_t>(properties_of(layout.element).bytes),
        });
      break;
    }
    case operation::convert_unsigned :
    {
      out.emit(
        spirv::opcode::uconvert,
        {
          constant_type(layout, item.kind),
          module_id(layout, item.result),
          module_id(layout, item.left),
        });
      break;
    }
    }
  }
  out.emit(spirv::opcode::function_end, {});
}

namespace detail
{

template<scalar Element>
constexpr
auto
emit_function_module(std::span<const instruction> instructions)
  -> std::vector<std::uint32_t>
{
  constexpr auto  properties = properties_of(kind_of<Element>);
  function_layout layout {
    .type          = 1U,
    .return_type   = 1U,
    .function_type = 2U,
    .function      = 3U,
    .offset        = 3U,
    .element       = kind_of<Element>,
  };
  layout.bool_type = label_id(layout, instructions) + 1U;

  layout.glsl_std_450 = layout.bool_type + 1U;
  spirv::writer out {layout.glsl_std_450 + 1U};
  out.emit(
    spirv::opcode::capability, {std::to_underlying(spirv::capability::shader)});
  if constexpr (std::same_as<Element, double>)
  {
    out.emit(
      spirv::opcode::capability,
      {std::to_underlying(spirv::capability::float64)});
  }
  else if constexpr (properties.bits == 64U)
  {
    out.emit(
      spirv::opcode::capability,
      {std::to_underlying(spirv::capability::int64)});
  }
  out.emit(
    spirv::opcode::capability,
    {std::to_underlying(spirv::capability::linkage)});
  out.emit(
    spirv::opcode::memory_model,
    {
      std::to_underlying(spirv::addressing_model::logical),
      std::to_underlying(spirv::memory_model::glsl450),
    });
  std::vector<std::uint32_t> glsl_import {layout.glsl_std_450};
  glsl_import.append_range(spirv::literal_string("GLSL.std.450"));
  out.emit(spirv::opcode::ext_inst_import, glsl_import);

  std::vector<std::uint32_t> decorate {
    layout.function,
    std::to_underlying(spirv::decoration::linkage_attributes),
  };
  decorate.append_range(spirv::literal_string(operation_symbol));
  decorate.push_back(std::to_underlying(spirv::linkage_type::exported));
  out.emit(spirv::opcode::decorate, decorate);

  if constexpr (properties.floating)
  {
    out.emit(spirv::opcode::type_float, {layout.type, properties.bits});
  }
  else
  {
    out.emit(
      spirv::opcode::type_int,
      {
        layout.type,
        properties.bits,
        properties.signed_integer ? 1U : 0U,
      });
  }
  out.emit(spirv::opcode::type_bool, {layout.bool_type});
  out.emit(
    spirv::opcode::type_function,
    {layout.function_type, layout.type, layout.type});

  emit_constants(out, layout, instructions);
  emit_definition(out, layout, instructions);
  return std::move(out).words();
}

} // namespace detail

export template<scalar Element, class Operation>
  requires (traceable<Operation, Element> &&
             std::tuple_size_v<typename arguments_of<Operation>::type> == 0UZ)
inline constexpr std::size_t word_count =
  detail::emit_function_module<Element>(detail::trace<Element, Operation>())
    .size();

export
template<scalar Element, class Operation>
  requires (
    traceable<Operation, Element> &&
    std::tuple_size_v<typename arguments_of<Operation>::type> == 0UZ)
consteval auto
compile(Operation) -> std::array<std::uint32_t, word_count<Element, Operation>>
{
  const std::vector<std::uint32_t> words =
    detail::emit_function_module<Element>(detail::trace<Element, Operation>());
  std::array<std::uint32_t, word_count<Element, Operation>> result {};
  std::ranges::copy(words, result.begin());
  return result;
}

} // namespace fiat
