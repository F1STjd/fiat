export module fiat:stage;

import std;

import :trace;
import :emit;
import :templates;
import :splice;

namespace fiat
{

export enum class stage_class : std::uint8_t
{
  elementwise,
  sink,
  scan,
  permute,
  contraction,
  opaque,
};

export enum class port_access : std::uint8_t
{
  read,
  write,
  read_write,
};

export template<scalar Element, port_access Access, std::uint32_t Size = 0U>
struct port
{
  using element_type = Element;
  static constexpr port_access   access {Access};
  static constexpr std::uint32_t size {Size};
};

export enum class collective_method : std::uint8_t
{
  workgroup,
  subgroup,
};

export enum class cooperative_epilogue_path : std::uint8_t
{
  workgroup_memory,
  per_element,
};

export struct device_chosen_t
{
  explicit device_chosen_t() = default;
};

export inline constexpr device_chosen_t device_chosen {};

export template<collective_method Method>
struct forced_path_t
{
  static constexpr collective_method method {Method};
};

export template<collective_method Method>
inline constexpr forced_path_t<Method> forced_path {};

export inline constexpr auto workgroup {
  forced_path<collective_method::workgroup>,
};

export inline constexpr auto subgroup {
  forced_path<collective_method::subgroup>,
};

template<class Path>
inline constexpr bool is_collective_path {false};

template<>
inline constexpr bool is_collective_path<device_chosen_t> {true};

template<collective_method Method>
inline constexpr bool is_collective_path<forced_path_t<Method>> {true};

export template<class Path>
concept collective_path = is_collective_path<Path>;

export template<collective_path Path>
inline constexpr std::optional<collective_method> collective_of {};

template<collective_method Method>
inline constexpr std::optional<collective_method>
  collective_of<forced_path_t<Method>> {Method};

export enum class scan_method : std::uint8_t
{
  reduce_then_scan,
  chained_scan,
};

export template<scan_method Method>
struct forced_scan_method_t
{
  static constexpr scan_method method {Method};
};

export inline constexpr std::uint32_t chained_scan_minimum_items {16U};

export template<class Method>
concept forced_chained_scan =
  std::same_as<Method, forced_scan_method_t<scan_method::chained_scan>>;

export template<scan_method Method>
inline constexpr forced_scan_method_t<Method> forced_scan_method {};

export inline constexpr auto reduce_then_scan {
  forced_scan_method<scan_method::reduce_then_scan>,
};

export inline constexpr auto chained_scan {
  forced_scan_method<scan_method::chained_scan>,
};

template<class Path>
inline constexpr bool is_scan_method_path {false};

template<>
inline constexpr bool is_scan_method_path<device_chosen_t> {true};

template<scan_method Method>
inline constexpr bool is_scan_method_path<forced_scan_method_t<Method>> {true};

export template<class Path>
concept scan_method_path = is_scan_method_path<Path>;

export template<scan_method_path Path>
inline constexpr std::optional<scan_method> scan_method_of {};

template<scan_method Method>
inline constexpr std::optional<scan_method>
  scan_method_of<forced_scan_method_t<Method>> {Method};

export enum class compact_method : std::uint8_t
{
  fallback_chain,
  fused_single_pass,
};

export template<compact_method Method>
struct forced_compact_method_t
{
  static constexpr compact_method method {Method};
};

export template<class Method>
concept forced_fused_compact = std::same_as<
  Method,
  forced_compact_method_t<compact_method::fused_single_pass>
>;

export template<compact_method Method>
inline constexpr forced_compact_method_t<Method> forced_compact_method {};

export enum class histogram_dispatch
{
  grid_stride,
  per_element,
};

export template<histogram_dispatch Dispatch>
struct histogram_dispatch_t
{
  static constexpr histogram_dispatch dispatch {Dispatch};
};

export template<histogram_dispatch Dispatch>
inline constexpr histogram_dispatch_t<Dispatch> histogram_dispatch_tag {};

export inline constexpr auto grid_stride_histogram {
  histogram_dispatch_tag<histogram_dispatch::grid_stride>,
};

export inline constexpr auto per_element_histogram {
  histogram_dispatch_tag<histogram_dispatch::per_element>,
};

template<class Tag>
inline constexpr bool is_histogram_dispatch_tag {false};

template<histogram_dispatch Dispatch>
inline constexpr bool
  is_histogram_dispatch_tag<histogram_dispatch_t<Dispatch>> {true};

export template<class Tag>
concept histogram_dispatch_tag_type = is_histogram_dispatch_tag<Tag>;

template<class Path>
inline constexpr bool is_compact_method_path {false};

template<>
inline constexpr bool is_compact_method_path<device_chosen_t> {true};

template<compact_method Method>
inline constexpr bool is_compact_method_path<forced_compact_method_t<Method>> {
  true
};

export template<class Path>
concept compact_method_path = is_compact_method_path<Path>;

export template<compact_method_path Path>
inline constexpr std::optional<compact_method> compact_method_of {};

template<compact_method Method>
inline constexpr std::optional<compact_method>
  compact_method_of<forced_compact_method_t<Method>> {Method};

export struct stage_schedule
{
  std::uint32_t                    group_size {};
  std::uint32_t                    group_size_y {1U};
  std::uint32_t                    items_per_invocation {1U};
  std::optional<collective_method> collective;
  std::optional<scan_method>       scan;
  std::optional<compact_method>    compact;
};

export enum class skeleton_kind : std::uint8_t
{
  transform,
  transform_with,
  zip_transform_two_inputs,
  reduce,
  reduce_two_inputs,
  inclusive_scan,
  exclusive_scan,
  histogram,
  tile_histogram,
  stable_scatter,
  scatter,
  predicate,
  compact,
  stencil,
  contract,
};

export constexpr
auto
is_reduce_skeleton(skeleton_kind skeleton) noexcept -> bool
{
  return skeleton == skeleton_kind::reduce ||
         skeleton == skeleton_kind::reduce_two_inputs;
}

export constexpr
auto
supports_subgroup_collective(skeleton_kind skeleton) noexcept -> bool
{
  return is_reduce_skeleton(skeleton) ||
         skeleton == skeleton_kind::inclusive_scan ||
         skeleton == skeleton_kind::exclusive_scan ||
         skeleton == skeleton_kind::histogram ||
         skeleton == skeleton_kind::tile_histogram ||
         skeleton == skeleton_kind::stable_scatter ||
         skeleton == skeleton_kind::compact;
}

export constexpr
auto
supports_tiling(skeleton_kind skeleton) noexcept -> bool
{
  return skeleton == skeleton_kind::tile_histogram ||
         skeleton == skeleton_kind::stable_scatter ||
         skeleton == skeleton_kind::inclusive_scan ||
         skeleton == skeleton_kind::exclusive_scan ||
         skeleton == skeleton_kind::compact;
}

export constexpr
auto
supports_chained_scan(skeleton_kind skeleton) noexcept -> bool
{
  return skeleton == skeleton_kind::inclusive_scan ||
         skeleton == skeleton_kind::exclusive_scan;
}

export enum class splice_point : std::uint8_t
{
  operation,
  combine,
  epilogue,
  key,
  predicate,
  uniform_operation,
  zip_operation,
};

export template<splice_point Point, class Operation>
struct splice_operation
{
  static constexpr splice_point point {Point};
  using operation_type = Operation;
};

export enum class dispatch_extent : std::uint8_t
{
  per_element,
  grid_stride,
  grid_2d,
};

export struct dispatch_rule
{
  std::string_view entry {};
  dispatch_extent  extent {dispatch_extent::per_element};
  std::uint32_t    maximum_groups {};
};

export struct workspace_sizes
{
  std::size_t table_bytes {};
  std::size_t ping_pong_bytes {};
  std::size_t scratch_bytes {};
  std::size_t chained_bytes {};

  [[nodiscard]]
  constexpr
  auto
  regions() const -> std::array<std::size_t, 4UZ>
  { return {table_bytes, ping_pong_bytes, scratch_bytes, chained_bytes}; }

  [[nodiscard]]
  constexpr
  auto
  region_count() const -> std::size_t
  {
    return std::size_t {table_bytes != 0UZ} +
           std::size_t {ping_pong_bytes != 0UZ} +
           std::size_t {scratch_bytes != 0UZ} +
           std::size_t {chained_bytes != 0UZ};
  }

  constexpr
  auto
  operator ==(const workspace_sizes&) const -> bool = default;
};

export inline constexpr std::uint32_t push_budget {256U};

export inline constexpr std::uint32_t skeleton_push_bytes {128U};

export struct dispatch_push
{
  static constexpr std::uint32_t address_bytes {8U};
  static constexpr std::uint32_t word_bytes {4U};

  std::uint32_t ports {};
  std::uint32_t arguments {};

  [[nodiscard]]
  constexpr
  auto
  address_offset(std::uint32_t port_index) const -> std::uint32_t
  { return address_bytes * port_index; }

  [[nodiscard]]
  constexpr
  auto
  count_offset() const -> std::uint32_t
  { return address_bytes * ports; }

  [[nodiscard]]
  constexpr
  auto
  first_offset() const -> std::uint32_t
  { return count_offset() + word_bytes; }

  [[nodiscard]]
  constexpr
  auto
  argument_offset() const -> std::uint32_t
  { return first_offset() + word_bytes; }

  [[nodiscard]]
  constexpr
  auto
  argument_member() const -> std::uint32_t
  { return ports + 2U; }

  [[nodiscard]]
  constexpr
  auto
  size() const -> std::uint32_t
  { return argument_offset() + word_bytes * arguments; }

  [[nodiscard]]
  constexpr
  auto
  argument_words_within(std::uint32_t budget) const -> std::uint32_t
  { return (budget - argument_offset()) / word_bytes; }
};

template<class Type>
inline constexpr bool is_port {false};

template<scalar Element, port_access Access, std::uint32_t Size>
inline constexpr bool is_port<port<Element, Access, Size>> {true};

template<class Ports>
inline constexpr bool is_port_tuple {false};

template<class... Ports>
inline constexpr bool is_port_tuple<std::tuple<Ports...>> {
  sizeof...(Ports) >= 1UZ && (is_port<Ports> && ...),
};

template<class Splice, class Element>
concept traceable_splice =
  requires {
    { Splice::point } -> std::convertible_to<splice_point>;
    typename Splice::operation_type;
  } &&
  ((Splice::point == splice_point::combine &&
     combinable<typename Splice::operation_type, Element>) ||
    (Splice::point == splice_point::key &&
      traceable_key<typename Splice::operation_type, Element>) ||
    (Splice::point == splice_point::predicate &&
      traceable_predicate<typename Splice::operation_type, Element>) ||
    (Splice::point == splice_point::uniform_operation &&
      uniform_traceable<
        typename Splice::operation_type,
        Element,
        typename Splice::operation_type::uniform_type
      >) ||
    (Splice::point == splice_point::zip_operation &&
      zip_traceable<typename Splice::operation_type, Element>) ||
    ((Splice::point == splice_point::operation ||
       Splice::point == splice_point::epilogue) &&
      traceable<typename Splice::operation_type, Element>));

template<class Element, class Splices>
inline constexpr bool is_splice_tuple {false};

template<class Element, class... Splices>
inline constexpr bool is_splice_tuple<Element, std::tuple<Splices...>> {
  (traceable_splice<Splices, Element> && ...),
};

template<class Dispatches>
inline constexpr bool is_dispatch_array {false};

template<std::size_t Count>
inline constexpr bool is_dispatch_array<std::array<dispatch_rule, Count>> {
  Count >= 1UZ,
};

template<class Splices>
struct splice_arguments;

template<class... Splices>
struct splice_arguments<std::tuple<Splices...>>
{
  using type = decltype(std::tuple_cat(
    std::declval<
      typename arguments_of<typename Splices::operation_type>::type
    >()...));
};

template<class Stage>
struct leading_arguments_of
{
  using type = std::tuple<>;
};

template<class Stage>
  requires requires { typename Stage::leading_arguments; }
struct leading_arguments_of<Stage>
{
  using type = typename Stage::leading_arguments;
};

template<class Stage>
inline constexpr std::size_t leading_slots =
  argument_words<typename leading_arguments_of<Stage>::type>;

export template<class Stage>
inline constexpr workspace_sizes workspace_of {};

export template<class Stage>
  requires requires { Stage::workspace; }
inline constexpr workspace_sizes workspace_of<Stage> {Stage::workspace};

export template<class Stage>
inline constexpr std::size_t workspace_port_count {
  workspace_of<Stage>.region_count(),
};

export template<class Stage>
  requires requires { Stage::workspace_ports; }
inline constexpr std::size_t workspace_port_count<Stage> {
  Stage::workspace_ports,
};

export template<class Stage, class Element>
concept archetype_stage =
  scalar<Element> &&
  requires {
    { Stage::kind } -> std::convertible_to<stage_class>;
    { Stage::skeleton } -> std::convertible_to<skeleton_kind>;
    { Stage::schedule } -> std::convertible_to<stage_schedule>;
    typename Stage::template ports<Element>;
    typename Stage::splices;
    typename std::remove_cvref_t<decltype(Stage::arguments)>;
    typename std::remove_cvref_t<decltype(Stage::dispatches)>;
  } &&
  is_port_tuple<typename Stage::template ports<Element>> &&
  is_splice_tuple<Element, typename Stage::splices> &&
  is_dispatch_array<std::remove_cvref_t<decltype(Stage::dispatches)>> &&
  std::same_as<
    std::remove_cvref_t<decltype(Stage::arguments)>,
    decltype(std::tuple_cat(
      std::declval<typename leading_arguments_of<Stage>::type>(),
      std::declval<typename splice_arguments<typename Stage::splices>::type>()))
  >;

export template<class Stage, class Element>
  requires archetype_stage<Stage, Element>
inline constexpr dispatch_push dispatch_push_of {
  .ports = static_cast<std::uint32_t>(
    std::tuple_size_v<typename Stage::template ports<Element>> +
    workspace_port_count<Stage>),
  .arguments = static_cast<std::uint32_t>(
    argument_words<std::remove_cvref_t<decltype(Stage::arguments)>>),
};

export template<class Stage, class Element>
  requires archetype_stage<Stage, Element>
inline constexpr dispatch_push skeleton_push_of {
  .ports = dispatch_push_of<Stage, Element>.ports,
  .arguments =
    dispatch_push_of<Stage, Element>.argument_words_within(skeleton_push_bytes),
};

template<scalar Element>
consteval
auto
element_words(
  std::span<const std::uint32_t> float_words,
  std::span<const std::uint32_t> int_words,
  std::span<const std::uint32_t> uint_words,
  std::span<const std::uint32_t> double_words,
  std::span<const std::uint32_t> int64_words,
  std::span<const std::uint32_t> uint64_words) -> std::span<const std::uint32_t>
{
  if constexpr (std::same_as<Element, float>) { return float_words; }
  else if constexpr (std::same_as<Element, std::int32_t>) { return int_words; }
  else if constexpr (std::same_as<Element, std::uint32_t>)
  {
    return uint_words;
  }
  else if constexpr (std::same_as<Element, double>) { return double_words; }
  else if constexpr (std::same_as<Element, std::int64_t>)
  {
    return int64_words;
  }
  else
  {
    return uint64_words;
  }
}

template<scalar Element>
consteval
auto
four_byte_element_words(
  std::span<const std::uint32_t> float_words,
  std::span<const std::uint32_t> int_words,
  std::span<const std::uint32_t> uint_words) -> std::span<const std::uint32_t>
{
  if constexpr (std::same_as<Element, float>) { return float_words; }
  else if constexpr (std::same_as<Element, std::int32_t>) { return int_words; }
  else
  {
    return uint_words;
  }
}

template<unsigned_scalar Element>
consteval
auto
key_words(
  std::span<const std::uint32_t> uint_words,
  std::span<const std::uint32_t> uint64_words) -> std::span<const std::uint32_t>
{
  if constexpr (std::same_as<Element, std::uint32_t>) { return uint_words; }
  else
  {
    return uint64_words;
  }
}

template<
  skeleton_kind     Skeleton,
  scalar            Element,
  collective_method Method = collective_method::workgroup,
  scan_method       Scan   = scan_method::reduce_then_scan
>
consteval
auto
skeleton_words() -> std::span<const std::uint32_t>
{
  static_assert(
    !std::same_as<Element, float16> || Skeleton == skeleton_kind::contract,
    "fiat float16 is an element of fiat::contract only");
  if constexpr (Method == collective_method::subgroup)
  {
    if constexpr (Skeleton == skeleton_kind::reduce)
    {
      return element_words<Element>(
        reduce_subgroup_float_words,
        reduce_subgroup_int_words,
        reduce_subgroup_uint_words,
        reduce_subgroup_double_words,
        reduce_subgroup_int64_words,
        reduce_subgroup_uint64_words);
    }
    else if constexpr (Skeleton == skeleton_kind::reduce_two_inputs)
    {
      return element_words<Element>(
        reduce_two_inputs_subgroup_float_words,
        reduce_two_inputs_subgroup_int_words,
        reduce_two_inputs_subgroup_uint_words,
        reduce_two_inputs_subgroup_double_words,
        reduce_two_inputs_subgroup_int64_words,
        reduce_two_inputs_subgroup_uint64_words);
    }
    else if constexpr (Skeleton == skeleton_kind::inclusive_scan)
    {
      if constexpr (Scan == scan_method::chained_scan)
      {
        static_assert(
          sizeof(Element) == sizeof(std::uint32_t),
          "fiat chained scan supports 4-byte elements only");
        if constexpr (sizeof(Element) == sizeof(std::uint32_t))
        {
          return four_byte_element_words<Element>(
            chained_scan_subgroup_inclusive_float_words,
            chained_scan_subgroup_inclusive_int_words,
            chained_scan_subgroup_inclusive_uint_words);
        }
        return {};
      }
      return element_words<Element>(
        scan_subgroup_inclusive_float_words,
        scan_subgroup_inclusive_int_words,
        scan_subgroup_inclusive_uint_words,
        scan_subgroup_inclusive_double_words,
        scan_subgroup_inclusive_int64_words,
        scan_subgroup_inclusive_uint64_words);
    }
    else if constexpr (Skeleton == skeleton_kind::exclusive_scan)
    {
      if constexpr (Scan == scan_method::chained_scan)
      {
        static_assert(
          sizeof(Element) == sizeof(std::uint32_t),
          "fiat chained scan supports 4-byte elements only");
        if constexpr (sizeof(Element) == sizeof(std::uint32_t))
        {
          return four_byte_element_words<Element>(
            chained_scan_subgroup_exclusive_float_words,
            chained_scan_subgroup_exclusive_int_words,
            chained_scan_subgroup_exclusive_uint_words);
        }
      }
      return element_words<Element>(
        scan_subgroup_exclusive_float_words,
        scan_subgroup_exclusive_int_words,
        scan_subgroup_exclusive_uint_words,
        scan_subgroup_exclusive_double_words,
        scan_subgroup_exclusive_int64_words,
        scan_subgroup_exclusive_uint64_words);
    }
    else if constexpr (Skeleton == skeleton_kind::compact)
    {
      return element_words<Element>(
        compact_subgroup_float_words,
        compact_subgroup_int_words,
        compact_subgroup_uint_words,
        compact_subgroup_double_words,
        compact_subgroup_int64_words,
        compact_subgroup_uint64_words);
    }
    else
    {
      static_assert(
        unsigned_scalar<Element>,
        "fiat histogram and scatter skeletons take std::uint32_t or "
        "std::uint64_t keys");
      if constexpr (Skeleton == skeleton_kind::histogram)
      {
        return key_words<Element>(
          histogram_subgroup_uint_words, histogram_subgroup_uint64_words);
      }
      else if constexpr (Skeleton == skeleton_kind::tile_histogram)
      {
        return key_words<Element>(
          tile_histogram_subgroup_uint_words,
          tile_histogram_subgroup_uint64_words);
      }
      else
      {
        return key_words<Element>(
          stable_scatter_subgroup_uint_words,
          stable_scatter_subgroup_uint64_words);
      }
    }
  }
  if constexpr (Skeleton == skeleton_kind::transform)
  {
    return element_words<Element>(
      transform_float_words,
      transform_int_words,
      transform_uint_words,
      transform_double_words,
      transform_int64_words,
      transform_uint64_words);
  }
  else if constexpr (Skeleton == skeleton_kind::transform_with)
  {
    return element_words<Element>(
      transform_with_float_words,
      transform_with_int_words,
      transform_with_uint_words,
      transform_with_double_words,
      transform_with_int64_words,
      transform_with_uint64_words);
  }
  else if constexpr (Skeleton == skeleton_kind::zip_transform_two_inputs)
  {
    return element_words<Element>(
      zip_transform_two_inputs_float_words,
      zip_transform_two_inputs_int_words,
      zip_transform_two_inputs_uint_words,
      zip_transform_two_inputs_double_words,
      zip_transform_two_inputs_int64_words,
      zip_transform_two_inputs_uint64_words);
  }
  else if constexpr (Skeleton == skeleton_kind::reduce)
  {
    return element_words<Element>(
      reduce_float_words,
      reduce_int_words,
      reduce_uint_words,
      reduce_double_words,
      reduce_int64_words,
      reduce_uint64_words);
  }
  else if constexpr (Skeleton == skeleton_kind::reduce_two_inputs)
  {
    return element_words<Element>(
      reduce_two_inputs_float_words,
      reduce_two_inputs_int_words,
      reduce_two_inputs_uint_words,
      reduce_two_inputs_double_words,
      reduce_two_inputs_int64_words,
      reduce_two_inputs_uint64_words);
  }
  else if constexpr (Skeleton == skeleton_kind::inclusive_scan)
  {
    if constexpr (Scan == scan_method::chained_scan)
    {
      static_assert(
        sizeof(Element) == sizeof(std::uint32_t),
        "fiat chained scan supports 4-byte elements only");
      if constexpr (sizeof(Element) == sizeof(std::uint32_t))
      {
        return four_byte_element_words<Element>(
          chained_scan_inclusive_float_words,
          chained_scan_inclusive_int_words,
          chained_scan_inclusive_uint_words);
      }
      return {};
    }
    return element_words<Element>(
      scan_inclusive_float_words,
      scan_inclusive_int_words,
      scan_inclusive_uint_words,
      scan_inclusive_double_words,
      scan_inclusive_int64_words,
      scan_inclusive_uint64_words);
  }
  else if constexpr (Skeleton == skeleton_kind::exclusive_scan)
  {
    if constexpr (Scan == scan_method::chained_scan)
    {
      static_assert(
        sizeof(Element) == sizeof(std::uint32_t),
        "fiat chained scan supports 4-byte elements only");
      if constexpr (sizeof(Element) == sizeof(std::uint32_t))
      {
        return four_byte_element_words<Element>(
          chained_scan_exclusive_float_words,
          chained_scan_exclusive_int_words,
          chained_scan_exclusive_uint_words);
      }
      return {};
    }
    return element_words<Element>(
      scan_exclusive_float_words,
      scan_exclusive_int_words,
      scan_exclusive_uint_words,
      scan_exclusive_double_words,
      scan_exclusive_int64_words,
      scan_exclusive_uint64_words);
  }
  else if constexpr (Skeleton == skeleton_kind::scatter)
  {
    return element_words<Element>(
      scatter_float_words,
      scatter_int_words,
      scatter_uint_words,
      scatter_double_words,
      scatter_int64_words,
      scatter_uint64_words);
  }
  else if constexpr (Skeleton == skeleton_kind::predicate)
  {
    return element_words<Element>(
      predicate_float_words,
      predicate_int_words,
      predicate_uint_words,
      predicate_double_words,
      predicate_int64_words,
      predicate_uint64_words);
  }
  else if constexpr (Skeleton == skeleton_kind::stencil)
  {
    static_assert(
      std::same_as<Element, float>,
      "fiat::stencil has a SPIR-V template for float only");
    return std::span<const std::uint32_t> {stencil_float_words};
  }
  else if constexpr (Skeleton == skeleton_kind::contract)
  {
    if constexpr (std::same_as<Element, float16>)
    {
      return std::span<const std::uint32_t> {contract_cooperative_words};
    }
    else
    {
      static_assert(
        std::same_as<Element, float>,
        "fiat::contract has a SPIR-V template for float only");
      return std::span<const std::uint32_t> {contract_float_words};
    }
  }
  else if constexpr (Skeleton == skeleton_kind::compact)
  {
    return element_words<Element>(
      compact_float_words,
      compact_int_words,
      compact_uint_words,
      compact_double_words,
      compact_int64_words,
      compact_uint64_words);
  }
  else
  {
    static_assert(
      unsigned_scalar<Element>,
      "fiat histogram and scatter skeletons take std::uint32_t or "
      "std::uint64_t keys");
    if constexpr (Skeleton == skeleton_kind::histogram)
    {
      return key_words<Element>(histogram_uint_words, histogram_uint64_words);
    }
    else if constexpr (Skeleton == skeleton_kind::tile_histogram)
    {
      return key_words<Element>(
        tile_histogram_uint_words, tile_histogram_uint64_words);
    }
    else
    {
      return key_words<Element>(
        stable_scatter_uint_words, stable_scatter_uint64_words);
    }
  }
}

constexpr
auto
symbol_of(splice_point point) -> std::string_view
{
  switch (point)
  {
  case splice_point::operation         : return operation_symbol;
  case splice_point::combine           : return combine_symbol;
  case splice_point::epilogue          : return epilogue_symbol;
  case splice_point::key               : return key_symbol;
  case splice_point::predicate         : return predicate_symbol;
  case splice_point::uniform_operation : return operation_symbol;
  case splice_point::zip_operation     : return operation_symbol;
  }
  std::unreachable();
}

template<class Splice>
inline constexpr std::size_t splice_slots =
  argument_words<typename arguments_of<typename Splice::operation_type>::type>;

template<class Splices, std::size_t... Earlier>
consteval
auto
first_slot(std::index_sequence<Earlier...>) -> std::size_t
{ return (0UZ + ... + splice_slots<std::tuple_element_t<Earlier, Splices>>); }

template<
  scalar Element,
  class Splice,
  std::size_t   FirstSlot,
  std::uint32_t ArgumentMember
>
constexpr
auto
trace_splice() -> std::vector<instruction>
{
  using operation_type = typename Splice::operation_type;
  if constexpr (Splice::point == splice_point::combine)
  {
    return detail::trace_binary<Element, operation_type>();
  }
  else if constexpr (Splice::point == splice_point::key)
  {
    return detail::trace_key<
      Element,
      operation_type,
      FirstSlot,
      ArgumentMember
    >();
  }
  else if constexpr (Splice::point == splice_point::predicate)
  {
    return trace_predicate<Element, operation_type, FirstSlot, ArgumentMember>();
  }
  else if constexpr (Splice::point == splice_point::uniform_operation)
  {
    static_assert(
      FirstSlot == 0UZ && ArgumentMember == uniform_argument_member,
      "a uniform operation reads its uniform from push_member 2 and its "
      "arguments from push member 5");
    return detail::trace_with_uniform<
      Element,
      typename operation_type::uniform_type,
      operation_type,
      ArgumentMember
    >();
  }
  else if constexpr (Splice::point == splice_point::zip_operation)
  {
    return detail::trace_zip<
      Element,
      operation_type,
      FirstSlot,
      ArgumentMember
    >();
  }
  else
  {
    return detail::trace_from_slot<
      Element,
      operation_type,
      FirstSlot,
      ArgumentMember
    >();
  }
}

template<class Stage>
using splice_positions =
  std::make_index_sequence<std::tuple_size_v<typename Stage::splices>>;

template<
  scalar Element,
  class Stage,
  collective_method         Method,
  scan_method               Scan,
  cooperative_epilogue_path EpiloguePath,
  std::size_t... Positions
>
constexpr
auto
stage_module(std::index_sequence<Positions...>) -> std::vector<std::uint32_t>
{
  using splices        = typename Stage::splices;
  using traced_element = std::conditional_t<
    Stage::skeleton == skeleton_kind::contract && sizeof...(Positions) != 0UZ,
    float,
    Element
  >;
  [[maybe_unused]]
  const std::array<std::vector<instruction>, sizeof...(Positions)> traced {
    trace_splice<
      traced_element,
      std::tuple_element_t<Positions, splices>,
      leading_slots<Stage> +
        first_slot<splices>(std::make_index_sequence<Positions> {}),
      dispatch_push_of<Stage, Element>.argument_member()
    >()...,
  };
  const std::array<detail::symbol_trace, sizeof...(Positions)> traces {
    detail::symbol_trace {
      .symbol = symbol_of(std::tuple_element_t<Positions, splices>::point),
      .instructions = traced[ Positions ],
    }...,
  };
  if constexpr (Stage::skeleton == skeleton_kind::contract)
  {
    const bool cooperative = std::same_as<typename Stage::input_type, float16>;
    const bool epilogue    = sizeof...(Positions) != 0UZ;
    const std::span<const std::uint32_t> words =
      cooperative
        ? (epilogue
              ? (EpiloguePath == cooperative_epilogue_path::per_element
                    ? std::span<
                        const std::uint32_t
                      > {contract_cooperative_per_element_epilogue_words}
                    : std::span<
                        const std::uint32_t
                      > {contract_cooperative_epilogue_words})
              : std::span<const std::uint32_t> {contract_cooperative_words})
        : (epilogue ? std::span<const std::uint32_t> {contract_epilogue_words}
                    : std::span<const std::uint32_t> {contract_float_words});
    if constexpr (sizeof...(Positions) != 0UZ)
    {
      return splice<float>(words, traces);
    }
    else
    {
      return splice<Element>(words, traces);
    }
  }
  else
  {
    if constexpr (
      Stage::skeleton == skeleton_kind::histogram &&
      requires { Stage::dispatch; })
    {
      if constexpr (Stage::dispatch == histogram_dispatch::grid_stride)
      {
        if constexpr (Method == collective_method::subgroup)
        {
          return splice<Element>(
            key_words<Element>(
              histogram_subgroup_grid_stride_uint_words,
              histogram_subgroup_grid_stride_uint64_words),
            traces);
        }
        else
        {
          return splice<Element>(
            key_words<Element>(
              histogram_grid_stride_uint_words,
              histogram_grid_stride_uint64_words),
            traces);
        }
      }
    }
    return splice<Element>(
      skeleton_words<Stage::skeleton, Element, Method, Scan>(), traces);
  }
}

export template<
  scalar                   Element,
  archetype_stage<Element> Stage,
  collective_method        Method =
    Stage::schedule.collective.value_or(collective_method::workgroup),
  scan_method Scan =
    Stage::schedule.scan.value_or(scan_method::reduce_then_scan),
  cooperative_epilogue_path EpiloguePath =
    cooperative_epilogue_path::workgroup_memory
>
inline constexpr std::size_t stage_word_count =
  stage_module<Element, Stage, Method, Scan, EpiloguePath>(
    splice_positions<Stage> {})
    .size();

export
template<
  scalar                   Element,
  archetype_stage<Element> Stage,
  collective_method        Method = Stage::schedule.collective.value_or(
    collective_method::workgroup),
  scan_method Scan = Stage::schedule.scan.value_or(
    scan_method::reduce_then_scan),
  cooperative_epilogue_path EpiloguePath =
    cooperative_epilogue_path::workgroup_memory
>
consteval auto
compile(const Stage&) -> std::array<
  std::uint32_t,
  stage_word_count<Element, Stage, Method, Scan, EpiloguePath>
>
{
  static_assert(
    Method == collective_method::workgroup ||
      supports_subgroup_collective(Stage::skeleton),
    "this fiat stage has no subgroup collective variant");
  static_assert(
    Scan == scan_method::reduce_then_scan ||
      supports_chained_scan(Stage::skeleton),
    "this fiat stage has no chained scan variant");
  static_assert(
    Scan == scan_method::reduce_then_scan ||
      sizeof(Element) == sizeof(std::uint32_t),
    "fiat chained scan supports 4-byte elements only");
  static_assert(
    Stage::schedule.compact != compact_method::fallback_chain,
    "fiat::compact with fallback_chain runs as predicate, exclusive_scan and "
    "scatter, not a single SPIR-V module");
  static_assert(
    Stage::schedule.group_size == 0U ||
      std::has_single_bit(Stage::schedule.group_size),
    "fiat stage group_size must be 0 (the context's) or a power of two");
  static_assert(
    Stage::schedule.items_per_invocation == 1U ||
      (supports_tiling(Stage::skeleton) && Stage::schedule.group_size != 0U),
    "fiat stage items_per_invocation must be 1, except on a tiled stage with a "
    "fixed group_size");
  static_assert(
    std::ranges::all_of(
      Stage::dispatches,
      [](const dispatch_rule& rule) -> bool {
        return rule.extent != dispatch_extent::grid_stride ||
               (rule.maximum_groups >= 1U && rule.maximum_groups <= 65'535U);
      }),
    "fiat grid_stride dispatches need maximum_groups in [1, 65535]");
  static_assert(
    dispatch_push_of<Stage, Element>.size() <= push_budget,
    "fiat stage ports and arguments must fit the 256-byte push budget");
  static_assert(
    dispatch_push_of<Stage, Element>.size() <= skeleton_push_bytes,
    "fiat stage ports and arguments must fit the 128-byte skeleton push block");
  const std::vector<std::uint32_t> words =
    stage_module<Element, Stage, Method, Scan, EpiloguePath>(
      splice_positions<Stage> {});
  std::array<
    std::uint32_t,
    stage_word_count<Element, Stage, Method, Scan, EpiloguePath>
  >
    result {};
  std::ranges::copy(words, result.begin());
  return result;
}

} // namespace fiat
