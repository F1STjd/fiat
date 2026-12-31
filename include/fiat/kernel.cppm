export module fiat:kernel;

import std;

import :trace;
import :emit;
import :templates;
import :splice;
import :stage;
import :operations;

namespace fiat
{

export inline constexpr std::size_t argument_capacity {26UZ};

namespace detail
{

export inline constexpr std::uint32_t partial_group_limit {1'024U};
static_assert(
  partial_group_limit <= 65'535U,
  "65535 is the Vulkan minimum of maxComputeWorkGroupCount[0]");

export inline constexpr std::size_t partial_scratch_bytes {
  8UZ + 4UZ * partial_group_limit
};
static_assert(partial_scratch_bytes == 4'104UZ, "counter + result + partials");

export template<scalar Element>
inline constexpr std::size_t partial_scratch_bytes_for {
  2UZ * sizeof(Element) + sizeof(Element) * partial_group_limit
};
static_assert(
  partial_scratch_bytes_for<std::uint32_t> == 4'104UZ,
  "32-bit counter + result + partials");
static_assert(
  partial_scratch_bytes_for<std::uint64_t> == 8'208UZ,
  "64-bit counter + result + partials");

export inline constexpr std::uint32_t chained_group_limit {65'535U};
static_assert(
  chained_group_limit <= 65'535U,
  "65535 is the Vulkan minimum of maxComputeWorkGroupCount[0]");

consteval
auto
chained_tile_limit(std::uint32_t items) -> std::size_t
{
  constexpr std::uint64_t element_limit {(1ULL << 31U) - 1ULL};
  const std::uint64_t     tile_elements {256ULL * items};
  return static_cast<std::size_t>(
    (element_limit + tile_elements - 1ULL) / tile_elements);
}

export template<std::uint32_t Items>
inline constexpr std::size_t chained_scratch_bytes {
  4UZ + 8UZ * chained_tile_limit(Items),
};
static_assert(
  chained_scratch_bytes<16U> == 4'194'308UZ,
  "counter + 8 bytes per tile for 2^31 - 1 elements at tile size 4096");
static_assert(
  chained_scratch_bytes<8U> == 8'388'612UZ,
  "counter + 8 bytes per tile for 2^31 - 1 elements at tile size 2048");

} // namespace detail

export template<scalar Element>
inline constexpr std::size_t partial_result_offset {sizeof(Element)};

export inline constexpr std::size_t stable_scatter_argument_capacity {20UZ};
export inline constexpr std::size_t compact_argument_capacity {22UZ};
export inline constexpr std::size_t reduce_two_inputs_argument_capacity {22UZ};

export inline constexpr std::string_view transform_entry {"fiat_transform"};

export inline constexpr std::string_view reduce_entry {"fiat_reduce"};

export inline constexpr std::string_view scan_upsweep_entry {
  "fiat_scan_upsweep"
};
export inline constexpr std::string_view scan_downsweep_entry {
  "fiat_scan_downsweep"
};
export inline constexpr std::string_view chained_scan_entry {
  "fiat_chained_scan"
};
export inline constexpr std::uint32_t group_size_constant_id {};

export inline constexpr std::string_view predicate_entry {"fiat_predicate"};

export inline constexpr std::string_view scatter_entry {"fiat_scatter"};
export inline constexpr std::string_view compact_entry {"fiat_compact"};

export inline constexpr std::string_view histogram_entry {"fiat_histogram"};
export inline constexpr std::string_view histogram_global_entry {
  "fiat_histogram_global"
};
export inline constexpr std::uint32_t buckets_constant_id {1U};
export inline constexpr std::uint32_t items_constant_id {3U};
export inline constexpr std::uint32_t subgroup_slots_constant_id {4U};
export inline constexpr std::uint32_t spin_limit_constant_id {5U};
export inline constexpr std::uint32_t tile_group_size {256U};
export inline constexpr std::uint32_t default_items_per_invocation {16U};
export inline constexpr std::uint32_t items_per_invocation_limit {32U};
export inline constexpr std::uint32_t partition_digit_bits_limit {11U};

namespace detail
{

export inline constexpr std::uint32_t adversarial_block_rate_constant_id {6U};
export inline constexpr std::uint32_t adversarial_mode_constant_id {7U};
export inline constexpr std::uint32_t adversarial_reverse_tiles_constant_id {
  8U
};

} // namespace detail

export inline constexpr std::string_view tile_histogram_entry {
  "fiat_tile_histogram"
};

export inline constexpr std::string_view stable_scatter_entry {
  "fiat_stable_scatter"
};
export inline constexpr std::uint32_t companions_constant_id {2U};

export template<class Operation>
struct transform_stage
{
  static constexpr stage_class    kind {stage_class::elementwise};
  static constexpr skeleton_kind  skeleton {skeleton_kind::transform};
  static constexpr stage_schedule schedule {};
  static constexpr std::array     dispatches {
    dispatch_rule {.entry = transform_entry},
  };

  template<scalar Element>
  using ports = std::tuple<
    port<Element, port_access::read>,
    port<Element, port_access::write>
  >;

  using splices =
    std::tuple<splice_operation<splice_point::operation, Operation>>;

  typename arguments_of<Operation>::type arguments {};
};

namespace detail
{

template<scalar Element, std::size_t>
using input_port = port<Element, port_access::read>;

template<scalar Element, class OutputPort, class Inputs>
struct indexed_ports;

template<scalar Element, class OutputPort, std::size_t... Inputs>
struct indexed_ports<Element, OutputPort, std::index_sequence<Inputs...>>
{
  using type = std::tuple<input_port<Element, Inputs>..., OutputPort>;
};

} // namespace detail

export template<
  class Operation,
  class Combine,
  class Identity,
  class Epilogue         = identity,
  collective_path Path   = device_chosen_t,
  std::size_t     Inputs = 1UZ
>
  requires (Inputs == 1UZ || Inputs == 2UZ)
struct reduce_stage
{
  static constexpr stage_class   kind {stage_class::sink};
  static constexpr skeleton_kind skeleton {
    Inputs == 2UZ ? skeleton_kind::reduce_two_inputs : skeleton_kind::reduce,
  };
  static constexpr stage_schedule schedule {.collective = collective_of<Path>};
  static constexpr std::array     dispatches {
    dispatch_rule {
      .entry          = reduce_entry,
      .extent         = dispatch_extent::grid_stride,
      .maximum_groups = detail::partial_group_limit,
    },
  };
  static constexpr workspace_sizes workspace {
    .scratch_bytes = detail::partial_scratch_bytes_for<Identity>,
  };

  static constexpr std::size_t input_count {Inputs};

  template<std::same_as<Identity> Element>
  using ports = typename detail::indexed_ports<
    Element,
    port<Element, port_access::write, 1U>,
    std::make_index_sequence<Inputs>
  >::type;

  using leading_arguments = std::tuple<Identity>;

  static constexpr splice_point head_splice_point {
    Inputs == 2UZ ? splice_point::zip_operation : splice_point::operation,
  };

  using splices = std::tuple<
    splice_operation<head_splice_point, Operation>,
    splice_operation<splice_point::combine, Combine>,
    splice_operation<splice_point::epilogue, Epilogue>
  >;

  decltype(std::tuple_cat(
    std::declval<leading_arguments>(),
    std::declval<typename arguments_of<Operation>::type>(),
    std::declval<typename arguments_of<Epilogue>::type>())) arguments {};
};

export template<
  class Operation,
  class Combine,
  class Identity,
  scan_mode Mode,
  class Epilogue          = identity,
  collective_path  Path   = device_chosen_t,
  std::uint32_t    Items  = default_items_per_invocation,
  scan_method_path Method = device_chosen_t
>
struct scan_stage
{
  static_assert(
    Items >= 1U && Items <= items_per_invocation_limit,
    "fiat::scan items per invocation must be between 1 and 32");
  static_assert(
    !forced_chained_scan<Method> || Items >= chained_scan_minimum_items,
    "fiat::scan_stage with a forced chained scan needs at least 16 items per "
    "invocation");
  static_assert(
    !forced_chained_scan<Method> || sizeof(Identity) == sizeof(std::uint32_t),
    "fiat::scan_stage with a forced chained scan supports 4-byte elements "
    "only");

  static constexpr stage_class   kind {stage_class::scan};
  static constexpr skeleton_kind skeleton {
    Mode == scan_mode::inclusive
      ? skeleton_kind::inclusive_scan
      : skeleton_kind::exclusive_scan,
  };
  static constexpr stage_schedule schedule {
    .group_size           = tile_group_size,
    .items_per_invocation = Items,
    .collective           = collective_of<Path>,
    .scan                 = scan_method_of<Method>,
  };
  static constexpr auto dispatches = [] consteval -> auto {
    if constexpr (scan_method_of<Method> == scan_method::chained_scan)
    {
      return std::array {
        dispatch_rule {
          .entry          = chained_scan_entry,
          .extent         = dispatch_extent::grid_stride,
          .maximum_groups = detail::chained_group_limit,
        },
      };
    }
    else
    {
      return std::array {
        dispatch_rule {
          .entry          = scan_upsweep_entry,
          .extent         = dispatch_extent::grid_stride,
          .maximum_groups = detail::partial_group_limit,
        },
        dispatch_rule {
          .entry          = scan_downsweep_entry,
          .extent         = dispatch_extent::grid_stride,
          .maximum_groups = detail::partial_group_limit,
        },
      };
    }
  }();
  static constexpr workspace_sizes workspace {
    .scratch_bytes =
      scan_method_of<Method> == scan_method::chained_scan
        ? 0UZ
        : detail::partial_scratch_bytes_for<Identity>,
    .chained_bytes =
      sizeof(Identity) != sizeof(std::uint32_t) ||
          scan_method_of<Method> == scan_method::reduce_then_scan ||
          (std::same_as<Method, device_chosen_t> &&
            Items < chained_scan_minimum_items)
        ? 0UZ
        : detail::chained_scratch_bytes<Items>,
  };
  static constexpr std::size_t workspace_ports {1UZ};

  template<std::same_as<Identity> Element>
  using ports = std::tuple<
    port<Element, port_access::read>,
    port<Element, port_access::write>
  >;

  using leading_arguments = std::tuple<Identity>;

  using splices = std::tuple<
    splice_operation<splice_point::operation, Operation>,
    splice_operation<splice_point::combine, Combine>,
    splice_operation<splice_point::epilogue, Epilogue>
  >;

  decltype(std::tuple_cat(
    std::declval<leading_arguments>(),
    std::declval<typename arguments_of<Operation>::type>(),
    std::declval<typename arguments_of<Epilogue>::type>())) arguments {};
};

export template<class Predicate, class... Arguments>
struct bound_predicate
{
  using argument_tuple = std::tuple<Arguments...>;

  template<scalar Element, class... Values>
    requires (
      (std::same_as<Values, value<Arguments>> && ...) &&
      traceable_predicate_call<Predicate, Element, Arguments...>)
  constexpr
  auto
  operator ()(const value<Element>& operand, const Values&... arguments) const
    -> value<bool>
  { return Predicate {}(operand, arguments...); }
};

export template<class Predicate>
struct predicate_stage
{
  static constexpr stage_class    kind {stage_class::elementwise};
  static constexpr skeleton_kind  skeleton {skeleton_kind::predicate};
  static constexpr stage_schedule schedule {};
  static constexpr std::array     dispatches {
    dispatch_rule {.entry = predicate_entry},
  };

  template<scalar Element>
  using ports = std::tuple<
    port<Element, port_access::read>,
    port<std::uint32_t, port_access::write>
  >;

  using splices =
    std::tuple<splice_operation<splice_point::predicate, Predicate>>;

  typename arguments_of<Predicate>::type arguments {};
};

export struct scatter_stage
{
  static constexpr stage_class    kind {stage_class::permute};
  static constexpr skeleton_kind  skeleton {skeleton_kind::scatter};
  static constexpr stage_schedule schedule {};
  static constexpr std::array     dispatches {
    dispatch_rule {.entry = scatter_entry},
  };

  template<scalar Element>
  using ports = std::tuple<
    port<Element, port_access::read>,
    port<Element, port_access::write>,
    port<std::uint32_t, port_access::read>,
    port<std::uint32_t, port_access::read>,
    port<std::uint32_t, port_access::write, 1U>
  >;

  using splices = std::tuple<>;

  std::tuple<> arguments {};
};

export
template<class Predicate, class... Arguments>
constexpr auto
predicate(Predicate, Arguments... arguments)
  -> predicate_stage<bound_predicate<Predicate, Arguments...>>
{
  static_assert(
    std::is_empty_v<Predicate>,
    "fiat::predicate cannot read lambda captures; pass runtime values as "
    "arguments: fiat::predicate(predicate, value)");
  static_assert(
    (scalar<Arguments> && ...),
    "fiat::predicate arguments must be a supported fiat::scalar");
  static_assert(
    argument_words<std::tuple<Arguments...>> <= argument_capacity,
    "fiat::predicate takes at most 26 runtime argument words");
  return {.arguments = {arguments...}};
}

export constexpr
auto
scatter() -> scatter_stage
{ return {}; }

export enum class histogram_mode : std::uint8_t
{
  privatized,
  global,
};

inline constexpr std::uint32_t privatized_bucket_limit {4'096U};

export template<
  std::uint32_t  Buckets,
  histogram_mode Mode,
  class Key,
  collective_path    Path     = device_chosen_t,
  histogram_dispatch Dispatch = histogram_dispatch::grid_stride
>
struct histogram_stage
{
  static_assert(Buckets >= 1U, "fiat::histogram needs at least one bucket");
  static_assert(
    Mode == histogram_mode::global || Buckets <= privatized_bucket_limit,
    "a privatized fiat::histogram keeps at most 4096 buckets in shared "
    "memory; use histogram_mode::global for more");

  static constexpr stage_class    kind {stage_class::sink};
  static constexpr skeleton_kind  skeleton {skeleton_kind::histogram};
  static constexpr stage_schedule schedule {.collective = collective_of<Path>};
  static constexpr std::array     dispatches {
    dispatch_rule {
      .entry =
        Mode == histogram_mode::privatized
          ? histogram_entry
          : histogram_global_entry,
      .extent =
        Dispatch == histogram_dispatch::grid_stride
          ? dispatch_extent::grid_stride
          : dispatch_extent::per_element,
      .maximum_groups =
        Dispatch == histogram_dispatch::grid_stride
          ? detail::partial_group_limit
          : 0U,
    },
  };
  static constexpr std::uint32_t      buckets {Buckets};
  static constexpr histogram_dispatch dispatch {Dispatch};

  template<unsigned_scalar Element>
  using ports = std::tuple<
    port<Element, port_access::read>,
    port<std::uint32_t, port_access::read_write, Buckets>
  >;

  using splices = std::tuple<splice_operation<splice_point::key, Key>>;

  typename arguments_of<Key>::type arguments {};
};

export template<class Key, class... Arguments>
struct bound_key : Key
{
  using argument_tuple = std::tuple<Arguments...>;

  template<unsigned_scalar Element, class... Values>
    requires (
      (std::same_as<Values, value<Arguments>> && ...) &&
      traceable_key_call<Key, Element, Arguments...>)
  constexpr
  auto
  operator ()(const value<Element>& operand, const Values&... arguments) const
    -> value<std::uint32_t>
  { return Key {}(operand, arguments...); }
};

export
template<
  std::uint32_t  Buckets,
  histogram_mode Mode = histogram_mode::privatized,
  class Key,
  class... Arguments
>
constexpr auto
histogram(Key, Arguments... arguments)
  -> histogram_stage<Buckets, Mode, bound_key<Key, Arguments...>>
{
  static_assert(
    std::is_empty_v<Key> && std::default_initializable<Key>,
    "fiat::histogram cannot read lambda captures; pass runtime values as "
    "arguments: fiat::histogram<Buckets>(key, value)");
  static_assert(
    (scalar<Arguments> && ...),
    "fiat::histogram arguments must be a supported fiat::scalar");
  static_assert(
    argument_words<std::tuple<Arguments...>> <= argument_capacity,
    "fiat::histogram takes at most 26 runtime argument words");
  static_assert(
    std::same_as<
      std::tuple<Arguments...>,
      typename arguments_of<bound_key<Key, Arguments...>>::type
    >,
    "fiat::histogram arguments must match the key");
  if constexpr (requires { Key::bits; })
  {
    static_assert(Key::bits < 32U, "fiat::digit bits must be less than 32");
    static_assert(
      Buckets == (Key::bits < 32U ? (1U << Key::bits) : 0U),
      "fiat::histogram buckets must equal 1U << bits");
  }
  static_assert(
    traceable_key<bound_key<Key, Arguments...>, std::uint32_t> ||
      traceable_key<bound_key<Key, Arguments...>, std::uint64_t>,
    "fiat::histogram key must return value<std::uint32_t> on std::uint32_t or "
    "std::uint64_t");
  return {.arguments = {arguments...}};
}

export
template<
  histogram_mode Mode = histogram_mode::privatized,
  class Key,
  class... Arguments
>
  requires requires { std::remove_cvref_t<Key>::bits; }
constexpr auto
histogram(Key key, Arguments... arguments) -> histogram_stage<
  (1U << std::remove_cvref_t<Key>::bits),
  Mode,
  bound_key<Key, Arguments...>
>
{
  return histogram<(1U << std::remove_cvref_t<Key>::bits), Mode>(
    key, arguments...);
}

static_assert(
  dispatch_push_of<
    histogram_stage<16U, histogram_mode::global, identity>,
    std::uint32_t
   >.argument_member() == 4U,
   "the histogram template reads its argument words from push member 4");
static_assert(
  skeleton_push_of<
    histogram_stage<16U, histogram_mode::global, identity>,
    std::uint32_t
  >.arguments == argument_capacity,
  "the histogram template keeps 26 argument words after the input and counts");
static_assert(
  !archetype_stage<histogram_stage<16U, histogram_mode::global, identity>, float>,
  "fiat histogram stages take std::uint32_t elements");

export template<
  std::uint32_t Buckets,
  class Key,
  collective_path Path  = device_chosen_t,
  std::uint32_t   Items = default_items_per_invocation
>
struct tile_histogram_stage
{
  static_assert(
    Buckets >= 1U, "fiat::tile_histogram needs at least one bucket");
  static_assert(
    Items >= 1U && Items <= items_per_invocation_limit,
    "fiat::tile_histogram items per invocation must be between 1 and 32");

  static constexpr stage_class    kind {stage_class::sink};
  static constexpr skeleton_kind  skeleton {skeleton_kind::tile_histogram};
  static constexpr stage_schedule schedule {
    .group_size           = tile_group_size,
    .items_per_invocation = Items,
    .collective           = collective_of<Path>,
  };
  static constexpr std::array dispatches {
    dispatch_rule {.entry = tile_histogram_entry},
  };
  static constexpr std::uint32_t buckets {Buckets};

  template<unsigned_scalar Element>
  using ports = std::tuple<
    port<Element, port_access::read>,
    port<std::uint32_t, port_access::write>
  >;

  using splices = std::tuple<splice_operation<splice_point::key, Key>>;

  typename arguments_of<Key>::type arguments {};
};

export
template<
  std::uint32_t Buckets,
  std::uint32_t Items = default_items_per_invocation,
  class Key,
  class... Arguments
>
constexpr auto
tile_histogram(Key, Arguments... arguments) -> tile_histogram_stage<
  Buckets,
  bound_key<Key, Arguments...>,
  device_chosen_t,
  Items
>
{
  static_assert(
    std::is_empty_v<Key> && std::default_initializable<Key>,
    "fiat::tile_histogram cannot read lambda captures; pass runtime values as "
    "arguments: fiat::tile_histogram<Buckets>(key, value)");
  static_assert(
    (scalar<Arguments> && ...),
    "fiat::tile_histogram arguments must be a supported fiat::scalar");
  static_assert(
    argument_words<std::tuple<Arguments...>> <= argument_capacity,
    "fiat::tile_histogram takes at most 26 runtime argument words");
  static_assert(
    std::same_as<
      std::tuple<Arguments...>,
      typename arguments_of<bound_key<Key, Arguments...>>::type
    >,
    "fiat::tile_histogram arguments must match the key");
  if constexpr (requires { Key::bits; })
  {
    static_assert(
      Key::bits >= 1U && Key::bits <= partition_digit_bits_limit,
      "fiat::tile_histogram bits must be inside the partition digit limit");
    static_assert(
      Buckets ==
        (Key::bits <= partition_digit_bits_limit ? (1U << Key::bits) : 0U),
      "fiat::tile_histogram buckets must equal 1U << bits");
  }
  static_assert(
    traceable_key<bound_key<Key, Arguments...>, std::uint32_t> ||
      traceable_key<bound_key<Key, Arguments...>, std::uint64_t>,
    "fiat::tile_histogram key must return value<std::uint32_t> on "
    "std::uint32_t or std::uint64_t");
  return {.arguments = {arguments...}};
}

static_assert(
  dispatch_push_of<tile_histogram_stage<16U, identity>, std::uint32_t>.argument_member() ==
    4U,
  "the tile-histogram template reads its argument words from push member 4");
static_assert(
  skeleton_push_of<tile_histogram_stage<16U, identity>, std::uint32_t>.arguments ==
    argument_capacity,
  "the tile-histogram template keeps 26 argument words after the input and "
  "histogram");

export
template<class Key, class... Arguments>
  requires requires { std::remove_cvref_t<Key>::bits; }
constexpr auto
tile_histogram(Key key, Arguments... arguments) -> tile_histogram_stage<
  (1U << std::remove_cvref_t<Key>::bits),
  bound_key<Key, Arguments...>,
  device_chosen_t,
  default_items_per_invocation
>
{
  return tile_histogram<(1U << std::remove_cvref_t<Key>::bits)>(
    key, arguments...);
}

export template<
  std::uint32_t Buckets,
  std::uint32_t Companions,
  class Key,
  collective_path Path  = device_chosen_t,
  std::uint32_t   Items = default_items_per_invocation
>
struct stable_scatter_stage
{
  static_assert(
    Buckets >= 1U, "fiat::stable_scatter needs at least one bucket");
  static_assert(
    Companions <= 1U, "fiat::stable_scatter carries at most one companion");
  static_assert(
    Items >= 1U && Items <= items_per_invocation_limit,
    "fiat::stable_scatter items per invocation must be between 1 and 32");

  static constexpr stage_class    kind {stage_class::permute};
  static constexpr skeleton_kind  skeleton {skeleton_kind::stable_scatter};
  static constexpr stage_schedule schedule {
    .group_size           = tile_group_size,
    .items_per_invocation = Items,
    .collective           = collective_of<Path>
  };
  static constexpr std::array dispatches {
    dispatch_rule {.entry = stable_scatter_entry},
  };
  static constexpr std::uint32_t buckets {Buckets};
  static constexpr std::uint32_t companions {Companions};

  template<unsigned_scalar Element>
  using ports = std::tuple<
    port<Element, port_access::read>,
    port<Element, port_access::write>,
    port<std::uint32_t, port_access::read>,
    port<std::uint32_t, port_access::read>,
    port<std::uint32_t, port_access::write>
  >;

  using splices = std::tuple<splice_operation<splice_point::key, Key>>;

  typename arguments_of<Key>::type arguments {};
};

export
template<
  std::uint32_t Buckets,
  std::uint32_t Companions = 0U,
  std::uint32_t Items      = default_items_per_invocation,
  class Key,
  class... Arguments
>
constexpr auto
stable_scatter(Key, Arguments... arguments) -> stable_scatter_stage<
  Buckets,
  Companions,
  bound_key<Key, Arguments...>,
  device_chosen_t,
  Items
>
{
  static_assert(
    std::is_empty_v<Key> && std::default_initializable<Key>,
    "fiat::stable_scatter cannot read lambda captures; pass runtime values as "
    "arguments: fiat::stable_scatter<Buckets>(key, value)");
  static_assert(
    (scalar<Arguments> && ...),
    "fiat::stable_scatter arguments must be a supported fiat::scalar");
  static_assert(
    argument_words<std::tuple<Arguments...>> <= stable_scatter_argument_capacity,
    "fiat::stable_scatter takes at most 20 runtime argument words");
  static_assert(
    std::same_as<
      std::tuple<Arguments...>,
      typename arguments_of<bound_key<Key, Arguments...>>::type
    >,
    "fiat::stable_scatter arguments must match the key");
  if constexpr (requires { Key::bits; })
  {
    static_assert(
      Key::bits >= 1U && Key::bits <= partition_digit_bits_limit,
      "fiat::stable_scatter bits must be inside the partition digit limit");
    static_assert(
      Buckets ==
        (Key::bits <= partition_digit_bits_limit ? (1U << Key::bits) : 0U),
      "fiat::stable_scatter buckets must equal 1U << bits");
  }
  static_assert(
    traceable_key<bound_key<Key, Arguments...>, std::uint32_t> ||
      traceable_key<bound_key<Key, Arguments...>, std::uint64_t>,
    "fiat::stable_scatter key must return value<std::uint32_t> on "
    "std::uint32_t or std::uint64_t");
  return {.arguments = {arguments...}};
}

static_assert(
  dispatch_push_of<stable_scatter_stage<16U, 0U, identity>, std::uint32_t>.argument_member() ==
    7U,
  "the stable-scatter template reads its argument words from push member 7");
static_assert(
  skeleton_push_of<stable_scatter_stage<16U, 0U, identity>, std::uint32_t>.arguments ==
    stable_scatter_argument_capacity,
  "the stable-scatter template keeps 20 argument words after its five ports");

export
template<class Key, class... Rest>
  requires requires { std::remove_cvref_t<Key>::bits; }
constexpr auto
stable_scatter(Key key, Rest... rest)
{
  constexpr std::uint32_t companions_tags {
    (0U + ... + (companions_tag<std::remove_cvref_t<Rest>> ? 1U : 0U)),
  };
  static_assert(
    companions_tags <= 1U,
    "fiat::stable_scatter takes at most one fiat::companions tag");

  constexpr std::uint32_t companion_count {
    [] consteval -> std::uint32_t {
      std::uint32_t count {};
      (
        [ & ] {
          if constexpr (companions_tag<std::remove_cvref_t<Rest>>)
          {
            count = std::remove_cvref_t<Rest>::count;
          }
        }(),
        ...);
      return count;
    }(),
  };

  const auto runtime = std::tuple_cat([ & ] {
    if constexpr (companions_tag<std::remove_cvref_t<Rest>>)
    {
      return std::tuple {};
    }
    else
    {
      return std::tuple {rest};
    }
  }()...);

  return [ & ]<std::size_t... Indexes>(std::index_sequence<Indexes...>) {
    return stable_scatter<
      (1U << std::remove_cvref_t<Key>::bits),
      companion_count
    >(key, std::get<Indexes>(runtime)...);
  }(std::make_index_sequence<std::tuple_size_v<decltype(runtime)>> {});
}

export template<class Operation, class... Arguments>
struct bound_operation
{
  using argument_tuple = std::tuple<Arguments...>;

  template<scalar Element, class... Values>
    requires (
      (std::same_as<Values, value<Arguments>> && ...) &&
      traceable_call<Operation, Element, Arguments...>)
  constexpr
  auto
  operator ()(value<Element>& operand, const Values&... arguments) const
    -> value<Element>
  {
    if constexpr (
      std::is_void_v<
        std::invoke_result_t<Operation, value<Element>&, const Values&...>
      >)
    {
      Operation {}(operand, arguments...);
      return operand;
    }
    else
    {
      return Operation {}(operand, arguments...);
    }
  }
};

template<
  class Operation,
  std::size_t First,
  scalar      Element,
  class Arguments,
  std::size_t... Slots
>
constexpr
void
apply_operation(
  value<Element>&                   operand,
  [[maybe_unused]] const Arguments& arguments,
  std::index_sequence<Slots...>)
{ operand = Operation {}(operand, std::get<First + Slots>(arguments)...); }

template<std::size_t Count>
consteval
auto
first_slots(const std::array<std::size_t, Count>& counts)
  -> std::array<std::size_t, Count>
{
  std::array<std::size_t, Count> result {};
  std::exclusive_scan(counts.begin(), counts.end(), result.begin(), 0UZ);
  return result;
}

export template<class... Operations>
struct chain
{
  using argument_tuple = decltype(std::tuple_cat(
    std::declval<typename Operations::argument_tuple>()...));

  static constexpr std::array<std::size_t, sizeof...(Operations)> counts {
    std::tuple_size_v<typename Operations::argument_tuple>...,
  };

  static constexpr std::array firsts = first_slots(counts);

  template<scalar Element, class... Arguments>
    requires (
      std::same_as<std::tuple<Arguments...>, argument_tuple> &&
      (traceable<Operations, Element> && ...))
  constexpr
  auto
  operator ()(value<Element>& operand, const value<Arguments>&... arguments)
    const -> value<Element>
  {
    const std::tuple<const value<Arguments>&...> all {arguments...};
    [ & ]<std::size_t... Positions>(std::index_sequence<Positions...>) {
      (apply_operation<Operations, firsts[ Positions ]>(
         operand, all, std::make_index_sequence<counts[ Positions ]> {}),
        ...);
    }(std::index_sequence_for<Operations...> {});
    return operand;
  }
};

export
template<class Operation, class... Arguments>
constexpr auto
transform(Operation, Arguments... arguments)
  -> transform_stage<chain<bound_operation<Operation, Arguments...>>>
{
  static_assert(
    std::is_empty_v<Operation>,
    "fiat::transform cannot read lambda captures; pass runtime values as "
    "arguments: fiat::transform(f, value)");
  static_assert(
    (scalar<Arguments> && ...),
    "fiat::transform arguments must be a supported fiat::scalar");
  static_assert(
    argument_words<std::tuple<Arguments...>> <= argument_capacity,
    "fiat::transform takes at most 26 runtime argument words");
  return {.arguments = {arguments...}};
}

export
template<class... Left, class... Right>
constexpr auto
fuse(
  transform_stage<chain<Left...>> left, transform_stage<chain<Right...>> right)
  -> transform_stage<chain<Left..., Right...>>
{
  static_assert(
    argument_words<typename chain<Left..., Right...>::argument_tuple> <=
      argument_capacity,
    "a fused fiat::transform chain takes at most 26 runtime argument words");
  return {.arguments = std::tuple_cat(left.arguments, right.arguments)};
}

export
template<class... Left, class... Right>
constexpr auto
operator |(
  transform_stage<chain<Left...>> left, transform_stage<chain<Right...>> right)
  -> transform_stage<chain<Left..., Right...>>
{ return fuse(left, right); }

template<scalar Element, class Operation>
consteval
auto
matches_transform_splice(transform_stage<Operation> stage) -> bool
{
  const std::vector<instruction> instructions =
    detail::trace<Element, Operation>();
  return std::ranges::equal(
    compile<Element>(stage),
    splice<Element>(
      skeleton_words<skeleton_kind::transform, Element>(),
      std::array {
        detail::symbol_trace {operation_symbol, instructions},
      }));
}

static_assert(
  matches_transform_splice<float>(transform(square {})),
  "the stage protocol compiles fiat::transform to the spliced template words");
static_assert(
  matches_transform_splice<std::int32_t>(
    transform(multiplies {}, 3) | transform(plus {}, 7)),
  "the stage protocol compiles fused arguments to the spliced template words");
static_assert(
  matches_transform_splice<std::uint32_t>(transform(minus {}, 2U)),
  "the stage protocol compiles fiat::transform to the spliced template words");
static_assert(
  skeleton_push_of<transform_stage<chain<>>, float>.size() == 128UZ,
  "the transform skeleton push block fits the 128-byte every Vulkan device "
  "guarantees");
static_assert(
  skeleton_push_of<transform_stage<chain<>>, float>.argument_offset() == 24UZ,
  "transform arguments start after two ports, count and first");

export template<scalar Uniform>
struct uniform_tag {};

export template<scalar Uniform, class Operation, class... Arguments>
struct bound_uniform_operation
{
  using argument_tuple = std::tuple<Arguments...>;
  using uniform_type   = Uniform;

  template<scalar Element, class... Values>
    requires (
      std::same_as<Element, Uniform> &&
      (std::same_as<Values, value<Arguments>> && ...) &&
      uniform_traceable_call<Operation, Element, Uniform, Arguments...>)
  constexpr
  auto
  operator ()(
    value<Element>&       operand,
    const value<Uniform>& uniform,
    const Values&... arguments) const -> value<Element>
  {
    if constexpr (
      std::is_void_v<std::invoke_result_t<
        Operation,
        value<Element>&,
        const value<Uniform>&,
        const Values&...
      >>)
    {
      Operation {}(operand, uniform, arguments...);
      return operand;
    }
    else
    {
      return Operation {}(operand, uniform, arguments...);
    }
  }
};

export template<scalar Uniform, class Operation>
struct transform_with_stage
{
  static constexpr stage_class    kind {stage_class::elementwise};
  static constexpr skeleton_kind  skeleton {skeleton_kind::transform_with};
  static constexpr stage_schedule schedule {};
  static constexpr std::array     dispatches {
    dispatch_rule {.entry = transform_entry},
  };

  template<scalar Element>
  using ports = std::tuple<
    port<Element, port_access::read>,
    port<Element, port_access::write>,
    port<Element, port_access::read, 1U>
  >;

  using splices =
    std::tuple<splice_operation<splice_point::uniform_operation, Operation>>;

  typename arguments_of<Operation>::type arguments {};
};

export
template<scalar Uniform, class Operation, class... Arguments>
constexpr auto
transform_with(Operation, Arguments... arguments) -> transform_with_stage<
  Uniform,
  bound_uniform_operation<Uniform, Operation, Arguments...>
>
{
  static_assert(
    std::is_empty_v<Operation>,
    "fiat::transform_with cannot read lambda captures; pass runtime values as "
    "arguments: fiat::transform_with<Uniform>(f, value)");
  static_assert(
    (scalar<Arguments> && ...),
    "fiat::transform_with arguments must be a supported fiat::scalar");
  static_assert(
    argument_words<std::tuple<Arguments...>> <= argument_capacity - 2UZ,
    "fiat::transform_with takes at most 24 runtime argument words");
  return {.arguments = {arguments...}};
}

export template<std::size_t Inputs, class Callable, class... Arguments>
struct bound_zip_operation
{
  using callable       = Callable;
  using argument_tuple = std::tuple<Arguments...>;

  static constexpr std::size_t input_count {Inputs};
};

export template<class Operation>
struct zip_transform_stage
{
  static constexpr stage_class   kind {stage_class::elementwise};
  static constexpr skeleton_kind skeleton {
    skeleton_kind::zip_transform_two_inputs,
  };
  static constexpr stage_schedule schedule {};
  static constexpr std::array     dispatches {
    dispatch_rule {.entry = transform_entry},
  };
  static constexpr std::size_t input_count {Operation::input_count};

  template<scalar Element>
  using ports = typename detail::indexed_ports<
    Element,
    port<Element, port_access::write>,
    std::make_index_sequence<input_count>
  >::type;

  using splices =
    std::tuple<splice_operation<splice_point::zip_operation, Operation>>;

  typename arguments_of<Operation>::type arguments {};
};

export
template<class InputCount, class Callable, class... Arguments>
  requires std::same_as<
    std::remove_cvref_t<decltype(InputCount::value)>,
    std::size_t
  >
constexpr auto
zip_transform(InputCount, Callable, Arguments... arguments)
  -> zip_transform_stage<
    bound_zip_operation<InputCount::value, Callable, Arguments...>
  >
{
  static_assert(
    InputCount::value == 2UZ,
    "fiat::zip_transform has SPIR-V templates for two input arrays only");
  static_assert(
    std::is_empty_v<Callable>,
    "fiat::zip_transform cannot read lambda captures; pass runtime values as "
    "arguments: fiat::zip_transform(std::cw<2UZ>, f, value)");
  static_assert(
    (scalar<Arguments> && ...),
    "fiat::zip_transform arguments must be a supported fiat::scalar");
  static_assert(
    argument_words<std::tuple<Arguments...>> <= argument_capacity - 2UZ,
    "fiat::zip_transform takes at most 24 runtime argument words");
  return {.arguments = {arguments...}};
}

template<scalar Element, class Operation>
consteval
auto
matches_zip_transform_splice(zip_transform_stage<Operation> stage) -> bool
{
  const std::vector<instruction> instructions = detail::trace_zip<
    Element,
    Operation,
    0UZ,
    dispatch_push_of<zip_transform_stage<Operation>, Element>.argument_member()
  >();
  return std::ranges::equal(
    compile<Element>(stage),
    splice<Element>(
      skeleton_words<skeleton_kind::zip_transform_two_inputs, Element>(),
      std::array {
        detail::symbol_trace {operation_symbol, instructions},
      }));
}

static_assert(
  matches_zip_transform_splice<float>(zip_transform(std::cw<2UZ>, plus {})),
  "the stage protocol compiles fiat::zip_transform to the spliced template "
  "words");
static_assert(
  matches_zip_transform_splice<std::uint64_t>(
    zip_transform(std::cw<2UZ>, multiplies {})),
  "the stage protocol compiles fiat::zip_transform to the spliced template "
  "words");
static_assert(
  matches_zip_transform_splice<float>(zip_transform(
    std::cw<2UZ>,
    [](auto& base, auto& scaled, auto factor) -> auto {
      return base + factor * scaled;
    },
    3.0F)),
  "the stage protocol compiles fused arguments to the spliced template words");
static_assert(
  skeleton_push_of<zip_transform_stage<bound_zip_operation<2UZ, plus>>, float>.argument_offset() ==
    32UZ,
  "zip_transform arguments start after the inputs, the output, count and "
  "first");

export
template<class Combine, class Identity>
constexpr auto
reduce(Combine, Identity identity) -> reduce_stage<chain<>, Combine, Identity>
{
  static_assert(
    std::is_empty_v<Combine>, "fiat::reduce cannot read lambda captures");
  static_assert(
    scalar<Identity>, "fiat::reduce identity must be a supported fiat::scalar");
  static_assert(
    std::tuple_size_v<typename arguments_of<Combine>::type> == 0UZ,
    "fiat::reduce combine operations take no runtime arguments; fuse a "
    "fiat::transform before the reduce instead");
  return {.arguments = {identity}};
}

export
template<class... Left, class Combine, class Identity, class Path>
constexpr auto
operator |(
  transform_stage<chain<Left...>>                          left,
  reduce_stage<chain<>, Combine, Identity, identity, Path> right)
  -> reduce_stage<chain<Left...>, Combine, Identity, identity, Path>
{ return {.arguments = std::tuple_cat(right.arguments, left.arguments)}; }

export
template<class Operation, class Combine, class Identity, class Path>
constexpr auto
operator |(
  zip_transform_stage<Operation>                           left,
  reduce_stage<chain<>, Combine, Identity, identity, Path> right)
  -> reduce_stage<Operation, Combine, Identity, identity, Path, 2UZ>
{
  using fused_stage =
    reduce_stage<Operation, Combine, Identity, identity, Path, 2UZ>;
  static_assert(
    argument_words<decltype(fused_stage::arguments)> <=
      reduce_two_inputs_argument_capacity,
    "a fused zip_transform and reduce takes at most 22 argument words, the "
    "identity included");
  return {.arguments = std::tuple_cat(right.arguments, left.arguments)};
}

template<class Epilogue, class... Next>
struct extended_epilogue;

template<class... Next>
struct extended_epilogue<identity, Next...>
{
  using type = chain<Next...>;
};

template<class... Current, class... Next>
struct extended_epilogue<chain<Current...>, Next...>
{
  using type = chain<Current..., Next...>;
};

export
template<
  class Operation,
  class Combine,
  class Identity,
  class Epilogue,
  class Path,
  std::size_t Inputs,
  class... Next
>
constexpr auto
operator |(
  reduce_stage<Operation, Combine, Identity, Epilogue, Path, Inputs> left,
  transform_stage<chain<Next...>>                                    right)
  -> reduce_stage<
    Operation,
    Combine,
    Identity,
    typename extended_epilogue<Epilogue, Next...>::type,
    Path,
    Inputs
  >
{ return {.arguments = std::tuple_cat(left.arguments, right.arguments)}; }

static_assert(
  skeleton_push_of<reduce_stage<chain<>, plus, float>, float>.argument_offset() ==
    32UZ,
  "reduce arguments start after the input, the result, the scratch, count and "
  "first");
static_assert(
  skeleton_push_of<reduce_stage<chain<>, plus, float>, float>.arguments == 24UZ,
  "reduce keeps 24 argument words after the result port; the identity takes "
  "the first");
static_assert(
  !archetype_stage<reduce_stage<chain<>, plus, std::uint32_t>, float>,
  "the reduce identity has the array's element type");

template<
  scalar Element,
  class Operation,
  class Combine,
  class Epilogue,
  class Path
>
consteval
auto
matches_reduce_two_inputs_splice(
  reduce_stage<Operation, Combine, Element, Epilogue, Path, 2UZ> stage) -> bool
{
  using stage_type =
    reduce_stage<Operation, Combine, Element, Epilogue, Path, 2UZ>;
  constexpr std::uint32_t argument_member {
    dispatch_push_of<stage_type, Element>.argument_member(),
  };
  constexpr std::size_t identity_slots {
    argument_words<typename stage_type::leading_arguments>,
  };
  constexpr std::size_t epilogue_slot {
    identity_slots + argument_words<typename arguments_of<Operation>::type>,
  };
  constexpr collective_method method {
    collective_of<Path>.value_or(collective_method::workgroup),
  };
  const std::vector<instruction> zip_instructions =
    detail::trace_zip<Element, Operation, identity_slots, argument_member>();
  const std::vector<instruction> combine_instructions =
    detail::trace_binary<Element, Combine>();
  const std::vector<instruction> epilogue_instructions =
    detail::trace_from_slot<Element, Epilogue, epilogue_slot, argument_member>();

  return std::ranges::equal(
    compile<Element>(stage),
    splice<Element>(
      skeleton_words<skeleton_kind::reduce_two_inputs, Element, method>(),
      std::array {
        detail::symbol_trace {
          .symbol       = operation_symbol,
          .instructions = zip_instructions,
        },
        detail::symbol_trace {
          .symbol       = combine_symbol,
          .instructions = combine_instructions,
        },
        detail::symbol_trace {
          .symbol       = epilogue_symbol,
          .instructions = epilogue_instructions,
        },
      }));
}

static_assert(
  matches_reduce_two_inputs_splice<float>(
    zip_transform(std::cw<2UZ>, multiplies {}) | reduce(plus {}, 0.0F)),
  "the stage protocol compiles fused zip_transform and reduce to the spliced "
  "template words");
static_assert(
  matches_reduce_two_inputs_splice<double>(
    zip_transform(std::cw<2UZ>, multiplies {}) | reduce(plus {}, 0.0)),
  "the stage protocol compiles fused zip_transform and reduce to the spliced "
  "template words");
static_assert(
  matches_reduce_two_inputs_splice<std::uint64_t>(
    zip_transform(std::cw<2UZ>, multiplies {}) |
    reduce(plus {}, std::uint64_t {0})),
  "the stage protocol compiles fused zip_transform and reduce to the spliced "
  "template words");
static_assert(
  matches_reduce_two_inputs_splice<std::int64_t>(
    zip_transform(std::cw<2UZ>, multiplies {}) |
    reduce(plus {}, std::int64_t {0})),
  "the stage protocol compiles fused zip_transform and reduce to the spliced "
  "template words");
static_assert(
  matches_reduce_two_inputs_splice<float>(
    zip_transform(
      std::cw<2UZ>,
      [](auto& base, auto& scaled, auto factor) -> auto {
        return factor * (base * scaled);
      },
      2.0F) |
    reduce(plus {}, 0.0F) |
    transform(plus {}, 1.0F)),
  "the stage protocol compiles fused arguments and epilogue to the spliced "
  "template words");

using zip_reduce_float_stage =
  decltype(zip_transform(std::cw<2UZ>, multiplies {}) | reduce(plus {}, 0.0F));
using zip_reduce_double_stage =
  decltype(zip_transform(std::cw<2UZ>, multiplies {}) | reduce(plus {}, 0.0));

static_assert(
  skeleton_push_of<zip_reduce_float_stage, float>.argument_offset() == 40UZ,
  "fused zip_transform and reduce arguments start after the two inputs, the "
  "result, the scratch, count and first");
static_assert(
  skeleton_push_of<zip_reduce_float_stage, float>.arguments ==
    reduce_two_inputs_argument_capacity,
  "fused zip_transform and reduce keeps 22 argument words after the four "
  "ports; the identity takes the first");
static_assert(
  dispatch_push_of<zip_reduce_float_stage, float>.argument_member() == 6U,
  "the fused zip_transform and reduce template reads its arguments from push "
  "member 6");
static_assert(
  skeleton_push_of<zip_reduce_double_stage, double>.size() == 128UZ,
  "the 64-bit fused zip_transform and reduce fits the 128-byte skeleton push "
  "block");
static_assert(
  !archetype_stage<
    decltype(zip_transform(std::cw<2UZ>, multiplies {}) | reduce(plus {}, 0U)),
    float
  >,
  "the fused zip_transform and reduce identity has the array's element type");

export
template<
  std::uint32_t Items = default_items_per_invocation,
  class Combine,
  class Identity
>
constexpr auto
inclusive_scan(Combine, Identity identity) -> scan_stage<
  chain<>,
  Combine,
  Identity,
  scan_mode::inclusive,
  fiat::identity,
  device_chosen_t,
  Items
>
{
  static_assert(
    std::is_empty_v<Combine>,
    "fiat::inclusive_scan cannot read lambda captures");
  static_assert(
    scalar<Identity>,
    "fiat::inclusive_scan identity must be a supported fiat::scalar");
  static_assert(
    std::tuple_size_v<typename arguments_of<Combine>::type> == 0UZ,
    "fiat::inclusive_scan combine operations take no runtime arguments; fuse a "
    "fiat::transform before the scan instead");
  return {.arguments = {identity}};
}

export
template<
  std::uint32_t Items = default_items_per_invocation,
  class Combine,
  class Identity
>
constexpr auto
exclusive_scan(Combine, Identity identity) -> scan_stage<
  chain<>,
  Combine,
  Identity,
  scan_mode::exclusive,
  fiat::identity,
  device_chosen_t,
  Items
>
{
  static_assert(
    std::is_empty_v<Combine>,
    "fiat::exclusive_scan cannot read lambda captures");
  static_assert(
    scalar<Identity>,
    "fiat::exclusive_scan identity must be a supported fiat::scalar");
  static_assert(
    std::tuple_size_v<typename arguments_of<Combine>::type> == 0UZ,
    "fiat::exclusive_scan combine operations take no runtime arguments; fuse a "
    "fiat::transform before the scan instead");
  return {.arguments = {identity}};
}

export
template<
  class... Left,
  class Combine,
  class Identity,
  scan_mode Mode,
  class Path,
  std::uint32_t Items,
  class ScanMethod
>
constexpr auto
operator |(
  transform_stage<chain<Left...>> left,
  scan_stage<chain<>, Combine, Identity, Mode, identity, Path, Items, ScanMethod>
    right)
  -> scan_stage<
    chain<Left...>,
    Combine,
    Identity,
    Mode,
    identity,
    Path,
    Items,
    ScanMethod
  >
{ return {.arguments = std::tuple_cat(right.arguments, left.arguments)}; }

export
template<
  class Operation,
  class Combine,
  class Identity,
  scan_mode Mode,
  class Epilogue,
  class Path,
  std::uint32_t Items,
  class ScanMethod,
  class... Next
>
constexpr auto
operator |(
  scan_stage<Operation, Combine, Identity, Mode, Epilogue, Path, Items, ScanMethod>
                                  left,
  transform_stage<chain<Next...>> right)
  -> scan_stage<
    Operation,
    Combine,
    Identity,
    Mode,
    typename extended_epilogue<Epilogue, Next...>::type,
    Path,
    Items,
    ScanMethod
  >
{ return {.arguments = std::tuple_cat(left.arguments, right.arguments)}; }

export
template<
  class Operation,
  class Combine,
  class Identity,
  class Epilogue,
  class Existing,
  std::size_t     Inputs,
  collective_path Path
>
constexpr auto
operator |(
  reduce_stage<Operation, Combine, Identity, Epilogue, Existing, Inputs> stage,
  Path) -> reduce_stage<Operation, Combine, Identity, Epilogue, Path, Inputs>
{ return {.arguments = std::move(stage.arguments)}; }

static_assert(
  matches_reduce_two_inputs_splice<float>(
    zip_transform(std::cw<2UZ>, multiplies {}) |
    reduce(plus {}, 0.0F) |
    forced_path<collective_method::subgroup>),
  "the stage protocol compiles the subgroup fused zip_transform and reduce to "
  "the spliced template words");

export
template<
  class Operation,
  class Combine,
  class Identity,
  scan_mode Mode,
  class Epilogue,
  class Existing,
  std::uint32_t Items,
  class ScanMethod,
  collective_method Path
>
constexpr auto
operator |(
  scan_stage<
    Operation,
    Combine,
    Identity,
    Mode,
    Epilogue,
    Existing,
    Items,
    ScanMethod
  > stage,
  forced_path_t<Path>)
  -> scan_stage<
    Operation,
    Combine,
    Identity,
    Mode,
    Epilogue,
    forced_path_t<Path>,
    Items,
    ScanMethod
  >
{ return {.arguments = std::move(stage.arguments)}; }

export
template<
  class Operation,
  class Combine,
  class Identity,
  scan_mode Mode,
  class Epilogue,
  class Path,
  std::uint32_t Items,
  class ExistingMethod,
  scan_method NewMethod
>
constexpr auto
operator |(
  scan_stage<
    Operation,
    Combine,
    Identity,
    Mode,
    Epilogue,
    Path,
    Items,
    ExistingMethod
  > stage,
  forced_scan_method_t<NewMethod>)
  -> scan_stage<
    Operation,
    Combine,
    Identity,
    Mode,
    Epilogue,
    Path,
    Items,
    forced_scan_method_t<NewMethod>
  >
{ return {.arguments = std::move(stage.arguments)}; }

export
template<
  class Operation,
  class Combine,
  class Identity,
  scan_mode Mode,
  class Epilogue,
  class Path,
  std::uint32_t Items,
  class ScanMethod
>
constexpr auto
operator |(
  scan_stage<Operation, Combine, Identity, Mode, Epilogue, Path, Items, ScanMethod>
    stage,
  device_chosen_t)
  -> scan_stage<
    Operation,
    Combine,
    Identity,
    Mode,
    Epilogue,
    device_chosen_t,
    Items,
    device_chosen_t
  >
{ return {.arguments = std::move(stage.arguments)}; }

export
template<
  std::uint32_t  Buckets,
  histogram_mode Mode,
  class Key,
  class Existing,
  histogram_dispatch ExistingDispatch,
  collective_path    Path
>
constexpr auto
operator |(
  histogram_stage<Buckets, Mode, Key, Existing, ExistingDispatch> stage, Path)
  -> histogram_stage<Buckets, Mode, Key, Path, ExistingDispatch>
{ return {.arguments = std::move(stage.arguments)}; }

export
template<
  std::uint32_t  Buckets,
  histogram_mode Mode,
  class Key,
  collective_path             Existing,
  histogram_dispatch          ExistingDispatch,
  histogram_dispatch_tag_type Tag
>
constexpr auto
operator |(
  histogram_stage<Buckets, Mode, Key, Existing, ExistingDispatch> stage, Tag)
  -> histogram_stage<Buckets, Mode, Key, Existing, Tag::dispatch>
{ return {.arguments = std::move(stage.arguments)}; }

export
template<
  std::uint32_t Buckets,
  class Key,
  class Existing,
  std::uint32_t   Items,
  collective_path Path
>
constexpr auto
operator |(tile_histogram_stage<Buckets, Key, Existing, Items> stage, Path)
  -> tile_histogram_stage<Buckets, Key, Path, Items>
{ return {.arguments = std::move(stage.arguments)}; }

export
template<
  std::uint32_t Buckets,
  std::uint32_t Companions,
  class Key,
  class Existing,
  std::uint32_t   Items,
  collective_path Path
>
constexpr auto
operator |(
  stable_scatter_stage<Buckets, Companions, Key, Existing, Items> stage, Path)
  -> stable_scatter_stage<Buckets, Companions, Key, Path, Items>
{ return {.arguments = std::move(stage.arguments)}; }

static_assert(
  skeleton_push_of<scan_stage<chain<>, plus, float, scan_mode::inclusive>, float>
    .argument_offset() == 32U,
  "scan arguments start after the input, the output, the scratch, count and "
  "first");
static_assert(
  skeleton_push_of<scan_stage<chain<>, plus, float, scan_mode::inclusive>, float>
    .arguments == 24U,
  "scan keeps 24 argument words; the identity takes the first");
static_assert(
  dispatch_push_of<scan_stage<chain<>, plus, float, scan_mode::inclusive>, float>
    .argument_member() == 5U,
  "the scan template reads its argument words from push member 5");
static_assert(
  !archetype_stage<
    scan_stage<chain<>, plus, std::uint32_t, scan_mode::inclusive>,
    float
  >,
  "the scan identity has the array's element type");

export template<
  class Predicate,
  collective_path     Path   = device_chosen_t,
  std::uint32_t       Items  = default_items_per_invocation,
  compact_method_path Method = device_chosen_t
>
struct compact_stage
{
  static_assert(
    Items >= 1U && Items <= items_per_invocation_limit,
    "fiat::compact items per invocation must be between 1 and 32");
  static_assert(
    !forced_fused_compact<Method> || Items >= chained_scan_minimum_items,
    "fiat::compact_stage with a forced fused compact needs at least 16 items "
    "per invocation");

  using predicate_type = Predicate;

  static constexpr stage_class    kind {stage_class::permute};
  static constexpr skeleton_kind  skeleton {skeleton_kind::compact};
  static constexpr stage_schedule schedule {
    .group_size           = tile_group_size,
    .items_per_invocation = Items,
    .collective           = collective_of<Path>,
    .compact              = compact_method_of<Method>,
  };
  static constexpr std::array dispatches {
    dispatch_rule {
      .entry          = compact_entry,
      .extent         = dispatch_extent::grid_stride,
      .maximum_groups = detail::chained_group_limit,
    },
  };
  static constexpr workspace_sizes workspace {
    .scratch_bytes =
      compact_method_of<Method> == compact_method::fused_single_pass
        ? 0UZ
        : detail::partial_scratch_bytes_for<std::uint32_t>,
    .chained_bytes =
      compact_method_of<Method> == compact_method::fallback_chain
        ? detail::chained_scratch_bytes<default_items_per_invocation>
      : compact_method_of<Method> == compact_method::fused_single_pass
        ? detail::chained_scratch_bytes<Items>
        : std::max(
            detail::chained_scratch_bytes<Items>,
            detail::chained_scratch_bytes<default_items_per_invocation>),
  };
  static constexpr std::size_t workspace_ports {1UZ};

  template<scalar Element>
  using ports = std::tuple<
    port<Element, port_access::read>,
    port<Element, port_access::write>,
    port<std::uint32_t, port_access::write, 1U>
  >;

  using splices =
    std::tuple<splice_operation<splice_point::predicate, Predicate>>;

  typename arguments_of<Predicate>::type arguments {};
};

export
template<
  std::uint32_t Items = default_items_per_invocation,
  class Predicate,
  class... Arguments
>
constexpr auto
compact(Predicate, Arguments... arguments) -> compact_stage<
  bound_predicate<Predicate, Arguments...>,
  device_chosen_t,
  Items
>
{
  static_assert(
    std::is_empty_v<Predicate>,
    "fiat::compact cannot read lambda captures; pass runtime values as "
    "arguments: fiat::compact(predicate, value)");
  static_assert(
    (scalar<Arguments> && ...),
    "fiat::compact arguments must be a supported fiat::scalar");
  static_assert(
    argument_words<std::tuple<Arguments...>> <= compact_argument_capacity,
    "fiat::compact takes at most 22 runtime argument words");
  return {.arguments = {arguments...}};
}

export
template<
  class Predicate,
  class Existing,
  std::uint32_t Items,
  class CompactMethod,
  collective_method Path
>
constexpr auto
operator |(
  compact_stage<Predicate, Existing, Items, CompactMethod> stage,
  forced_path_t<Path>)
  -> compact_stage<Predicate, forced_path_t<Path>, Items, CompactMethod>
{ return {.arguments = std::move(stage.arguments)}; }

export
template<
  class Predicate,
  class Path,
  std::uint32_t Items,
  class ExistingMethod,
  compact_method NewMethod
>
constexpr auto
operator |(
  compact_stage<Predicate, Path, Items, ExistingMethod> stage,
  forced_compact_method_t<NewMethod>)
  -> compact_stage<Predicate, Path, Items, forced_compact_method_t<NewMethod>>
{ return {.arguments = std::move(stage.arguments)}; }

export
template<class Predicate, class Path, std::uint32_t Items, class CompactMethod>
constexpr auto
operator |(
  compact_stage<Predicate, Path, Items, CompactMethod> stage, device_chosen_t)
  -> compact_stage<Predicate, device_chosen_t, Items, device_chosen_t>
{ return {.arguments = std::move(stage.arguments)}; }

static_assert(
  skeleton_push_of<compact_stage<bound_predicate<greater, float>>, float>.argument_offset() ==
    40U,
  "compact arguments start after input, output, kept_count, chained, count and "
  "first");
static_assert(
  skeleton_push_of<compact_stage<bound_predicate<greater, float>>, float>.arguments ==
    compact_argument_capacity,
  "compact keeps 22 argument words after its four ports");
static_assert(
  dispatch_push_of<compact_stage<bound_predicate<greater, float>>, float>.argument_member() ==
    6U,
  "the compact template reads its argument words from push member 6");
static_assert(
  skeleton_push_of<compact_stage<bound_predicate<greater, double>>, double>.size() ==
    128U,
  "64-bit compact fits the 128-byte skeleton push block");
static_assert(
  !archetype_stage<compact_stage<bound_predicate<greater, std::uint32_t>>, float>,
  "compact runtime arguments match the array element type");

export inline constexpr std::string_view stencil_entry {"fiat_stencil"};
export inline constexpr std::uint32_t    stencil_group_size_x {32U};
export inline constexpr std::uint32_t    stencil_group_size_y {8U};
export inline constexpr std::uint32_t    stencil_group_size_y_constant_id {9U};

export struct stencil_stage
{
  static constexpr stage_class    kind {stage_class::elementwise};
  static constexpr skeleton_kind  skeleton {skeleton_kind::stencil};
  static constexpr stage_schedule schedule {
    .group_size   = stencil_group_size_x,
    .group_size_y = stencil_group_size_y,
  };
  static constexpr std::array dispatches {
    dispatch_rule {
      .entry  = stencil_entry,
      .extent = dispatch_extent::grid_2d,
    },
  };

  template<scalar Element>
  using ports = std::tuple<
    port<Element, port_access::read>,
    port<Element, port_access::write>
  >;

  using splices = std::tuple<>;

  using leading_arguments = std::tuple<float>;

  std::tuple<float> arguments {};
};

export constexpr
auto
stencil(float weight) -> stencil_stage
{ return {.arguments = {weight}}; }

static_assert(
  skeleton_push_of<stencil_stage, float>.argument_offset() == 24UZ,
  "stencil arguments start after the two addresses, the width and the "
  "height");
static_assert(
  std::ranges::equal(compile<float>(stencil(0.25F)), stencil_float_words),
  "fiat::stencil compiles to the stencil template words");

export inline constexpr std::string_view contract_entry {"fiat_contract"};
export inline constexpr std::uint32_t    contract_tile {16U};
export inline constexpr std::uint32_t    contract_output_tile {64U};
export inline constexpr std::uint32_t    contract_tile_rows_constant_id {10U};
export inline constexpr std::uint32_t contract_tile_columns_constant_id {11U};
export inline constexpr std::uint32_t contract_tile_inner_constant_id {12U};

export template<
  scalar Input   = float,
  scalar Output  = float,
  class Epilogue = identity
>
struct contract_stage
{
  static_assert(
    (std::same_as<Input, float> && std::same_as<Output, float>) ||
      (std::same_as<Input, float16> && std::same_as<Output, float>),
    "fiat::contract takes float inputs with a float output, or float16 "
    "inputs with a float output");

  static constexpr stage_class    kind {stage_class::contraction};
  static constexpr skeleton_kind  skeleton {skeleton_kind::contract};
  static constexpr stage_schedule schedule {
    .group_size   = contract_tile,
    .group_size_y = contract_tile,
  };
  static constexpr std::array dispatches {
    dispatch_rule {
      .entry  = contract_entry,
      .extent = dispatch_extent::grid_2d,
    },
  };

  template<scalar Element>
  using ports = std::tuple<
    port<
      std::conditional_t<std::same_as<Input, float>, Element, Input>,
      port_access::read
    >,
    port<
      std::conditional_t<std::same_as<Input, float>, Element, Input>,
      port_access::read
    >,
    port<
      std::conditional_t<std::same_as<Input, float>, Element, Output>,
      port_access::write
    >
  >;

  using input_type  = Input;
  using output_type = Output;

  using splices = std::conditional_t<
    std::same_as<Epilogue, identity>,
    std::tuple<>,
    std::tuple<splice_operation<splice_point::epilogue, Epilogue>>
  >;

  using leading_arguments = std::conditional_t<
    std::same_as<Epilogue, identity>,
    std::tuple<>,
    std::tuple<std::uint32_t>
  >;

  decltype(std::tuple_cat(
    std::declval<leading_arguments>(),
    std::declval<typename arguments_of<Epilogue>::type>())) arguments {};
};

export
template<scalar Input = float, scalar Output = float>
constexpr auto
contract() -> contract_stage<Input, Output>
{ return {}; }

export
template<scalar Input, scalar Output, class Epilogue, class... Next>
constexpr auto
operator |(
  contract_stage<Input, Output, Epilogue> left,
  transform_stage<chain<Next...>>         right)
  -> contract_stage<
    Input,
    Output,
    typename extended_epilogue<Epilogue, Next...>::type
  >
{
  using fused_stage = contract_stage<
    Input,
    Output,
    typename extended_epilogue<Epilogue, Next...>::type
  >;
  static_assert(
    argument_words<decltype(fused_stage::arguments)> <= 24UZ,
    "a fiat::contract epilogue takes at most 23 argument words after the inner "
    "extent");
  if constexpr (std::same_as<Epilogue, identity>)
  {
    return {
      .arguments = std::tuple_cat(
        std::tuple<std::uint32_t> {0U}, left.arguments, right.arguments),
    };
  }
  else
  {
    return {.arguments = std::tuple_cat(left.arguments, right.arguments)};
  }
}

static_assert(
  skeleton_push_of<contract_stage<>, float>.argument_offset() == 32UZ,
  "contract inner extent starts after the three addresses, the columns and "
  "the rows");
static_assert(
  std::ranges::equal(compile<float>(contract()), contract_float_words),
  "fiat::contract compiles to the contract template words");
static_assert(
  std::ranges::equal(
    compile<float16>(contract<float16>()), contract_cooperative_words),
  "fiat::contract with float16 inputs compiles to the cooperative-matrix "
  "contract template words");

} // namespace fiat
