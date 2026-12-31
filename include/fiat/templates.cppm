export module fiat:templates;

import std;

import :spirv;
import :trace;

namespace fiat
{

inline
void
template_error([[maybe_unused]] std::string_view reason)
{}

template<std::size_t Size>
  requires (Size % sizeof(std::uint32_t) == 0UZ)
consteval
auto
assemble_words(const std::array<unsigned char, Size>& bytes)
  -> std::array<std::uint32_t, Size / sizeof(std::uint32_t)>
{
  static_assert(
    std::endian::native == std::endian::little,
    "assemble_words reads embedded SPIR-V as little-endian words");
  auto words = std::bit_cast<
    std::array<std::uint32_t, Size / sizeof(std::uint32_t)>
  >(bytes);
  if (words.front() != spirv::magic)
  {
    template_error("an embedded template does not start with the SPIR-V magic");
  }
  return words;
}

#if defined(__clang__)
  #pragma clang diagnostic push
  #pragma clang diagnostic ignored "-Wc23-extensions"
#endif

inline constexpr auto transform_float_words =
  assemble_words(std::to_array<unsigned char>({
#embed "transform_float.spv"
  }));
inline constexpr auto transform_int_words =
  assemble_words(std::to_array<unsigned char>({
#embed "transform_int.spv"
  }));
inline constexpr auto transform_uint_words =
  assemble_words(std::to_array<unsigned char>({
#embed "transform_uint.spv"
  }));
inline constexpr auto transform_double_words =
  assemble_words(std::to_array<unsigned char>({
#embed "transform_double.spv"
  }));
inline constexpr auto transform_int64_words =
  assemble_words(std::to_array<unsigned char>({
#embed "transform_int64.spv"
  }));
inline constexpr auto transform_uint64_words =
  assemble_words(std::to_array<unsigned char>({
#embed "transform_uint64.spv"
  }));

inline constexpr auto transform_with_float_words =
  assemble_words(std::to_array<unsigned char>({
#embed "transform_with_float.spv"
  }));
inline constexpr auto transform_with_int_words =
  assemble_words(std::to_array<unsigned char>({
#embed "transform_with_int.spv"
  }));
inline constexpr auto transform_with_uint_words =
  assemble_words(std::to_array<unsigned char>({
#embed "transform_with_uint.spv"
  }));
inline constexpr auto transform_with_double_words =
  assemble_words(std::to_array<unsigned char>({
#embed "transform_with_double.spv"
  }));
inline constexpr auto transform_with_int64_words =
  assemble_words(std::to_array<unsigned char>({
#embed "transform_with_int64.spv"
  }));
inline constexpr auto transform_with_uint64_words =
  assemble_words(std::to_array<unsigned char>({
#embed "transform_with_uint64.spv"
  }));

inline constexpr auto zip_transform_two_inputs_float_words =
  assemble_words(std::to_array<unsigned char>({
#embed "zip_transform_two_inputs_float.spv"
  }));
inline constexpr auto zip_transform_two_inputs_int_words =
  assemble_words(std::to_array<unsigned char>({
#embed "zip_transform_two_inputs_int.spv"
  }));
inline constexpr auto zip_transform_two_inputs_uint_words =
  assemble_words(std::to_array<unsigned char>({
#embed "zip_transform_two_inputs_uint.spv"
  }));
inline constexpr auto zip_transform_two_inputs_double_words =
  assemble_words(std::to_array<unsigned char>({
#embed "zip_transform_two_inputs_double.spv"
  }));
inline constexpr auto zip_transform_two_inputs_int64_words =
  assemble_words(std::to_array<unsigned char>({
#embed "zip_transform_two_inputs_int64.spv"
  }));
inline constexpr auto zip_transform_two_inputs_uint64_words =
  assemble_words(std::to_array<unsigned char>({
#embed "zip_transform_two_inputs_uint64.spv"
  }));

inline constexpr auto reduce_float_words =
  assemble_words(std::to_array<unsigned char>({
#embed "reduce_float.spv"
  }));
inline constexpr auto reduce_int_words =
  assemble_words(std::to_array<unsigned char>({
#embed "reduce_int.spv"
  }));
inline constexpr auto reduce_uint_words =
  assemble_words(std::to_array<unsigned char>({
#embed "reduce_uint.spv"
  }));
inline constexpr auto reduce_double_words =
  assemble_words(std::to_array<unsigned char>({
#embed "reduce_double.spv"
  }));
inline constexpr auto reduce_int64_words =
  assemble_words(std::to_array<unsigned char>({
#embed "reduce_int64.spv"
  }));
inline constexpr auto reduce_uint64_words =
  assemble_words(std::to_array<unsigned char>({
#embed "reduce_uint64.spv"
  }));

inline constexpr auto reduce_two_inputs_float_words =
  assemble_words(std::to_array<unsigned char>({
#embed "reduce_two_inputs_float.spv"
  }));
inline constexpr auto reduce_two_inputs_int_words =
  assemble_words(std::to_array<unsigned char>({
#embed "reduce_two_inputs_int.spv"
  }));
inline constexpr auto reduce_two_inputs_uint_words =
  assemble_words(std::to_array<unsigned char>({
#embed "reduce_two_inputs_uint.spv"
  }));
inline constexpr auto reduce_two_inputs_double_words =
  assemble_words(std::to_array<unsigned char>({
#embed "reduce_two_inputs_double.spv"
  }));
inline constexpr auto reduce_two_inputs_int64_words =
  assemble_words(std::to_array<unsigned char>({
#embed "reduce_two_inputs_int64.spv"
  }));
inline constexpr auto reduce_two_inputs_uint64_words =
  assemble_words(std::to_array<unsigned char>({
#embed "reduce_two_inputs_uint64.spv"
  }));

inline constexpr auto reduce_subgroup_float_words =
  assemble_words(std::to_array<unsigned char>({
#embed "reduce_subgroup_float.spv"
  }));
inline constexpr auto reduce_subgroup_int_words =
  assemble_words(std::to_array<unsigned char>({
#embed "reduce_subgroup_int.spv"
  }));
inline constexpr auto reduce_subgroup_uint_words =
  assemble_words(std::to_array<unsigned char>({
#embed "reduce_subgroup_uint.spv"
  }));
inline constexpr auto reduce_subgroup_double_words =
  assemble_words(std::to_array<unsigned char>({
#embed "reduce_subgroup_double.spv"
  }));
inline constexpr auto reduce_subgroup_int64_words =
  assemble_words(std::to_array<unsigned char>({
#embed "reduce_subgroup_int64.spv"
  }));
inline constexpr auto reduce_subgroup_uint64_words =
  assemble_words(std::to_array<unsigned char>({
#embed "reduce_subgroup_uint64.spv"
  }));

inline constexpr auto reduce_two_inputs_subgroup_float_words =
  assemble_words(std::to_array<unsigned char>({
#embed "reduce_two_inputs_subgroup_float.spv"
  }));
inline constexpr auto reduce_two_inputs_subgroup_int_words =
  assemble_words(std::to_array<unsigned char>({
#embed "reduce_two_inputs_subgroup_int.spv"
  }));
inline constexpr auto reduce_two_inputs_subgroup_uint_words =
  assemble_words(std::to_array<unsigned char>({
#embed "reduce_two_inputs_subgroup_uint.spv"
  }));
inline constexpr auto reduce_two_inputs_subgroup_double_words =
  assemble_words(std::to_array<unsigned char>({
#embed "reduce_two_inputs_subgroup_double.spv"
  }));
inline constexpr auto reduce_two_inputs_subgroup_int64_words =
  assemble_words(std::to_array<unsigned char>({
#embed "reduce_two_inputs_subgroup_int64.spv"
  }));
inline constexpr auto reduce_two_inputs_subgroup_uint64_words =
  assemble_words(std::to_array<unsigned char>({
#embed "reduce_two_inputs_subgroup_uint64.spv"
  }));

inline constexpr auto scan_inclusive_float_words =
  assemble_words(std::to_array<unsigned char>({
#embed "scan_inclusive_float.spv"
  }));
inline constexpr auto scan_inclusive_int_words =
  assemble_words(std::to_array<unsigned char>({
#embed "scan_inclusive_int.spv"
  }));
inline constexpr auto scan_inclusive_uint_words =
  assemble_words(std::to_array<unsigned char>({
#embed "scan_inclusive_uint.spv"
  }));
inline constexpr auto scan_inclusive_double_words =
  assemble_words(std::to_array<unsigned char>({
#embed "scan_inclusive_double.spv"
  }));
inline constexpr auto scan_inclusive_int64_words =
  assemble_words(std::to_array<unsigned char>({
#embed "scan_inclusive_int64.spv"
  }));
inline constexpr auto scan_inclusive_uint64_words =
  assemble_words(std::to_array<unsigned char>({
#embed "scan_inclusive_uint64.spv"
  }));
inline constexpr auto scan_exclusive_float_words =
  assemble_words(std::to_array<unsigned char>({
#embed "scan_exclusive_float.spv"
  }));
inline constexpr auto scan_exclusive_int_words =
  assemble_words(std::to_array<unsigned char>({
#embed "scan_exclusive_int.spv"
  }));
inline constexpr auto scan_exclusive_uint_words =
  assemble_words(std::to_array<unsigned char>({
#embed "scan_exclusive_uint.spv"
  }));
inline constexpr auto scan_exclusive_double_words =
  assemble_words(std::to_array<unsigned char>({
#embed "scan_exclusive_double.spv"
  }));
inline constexpr auto scan_exclusive_int64_words =
  assemble_words(std::to_array<unsigned char>({
#embed "scan_exclusive_int64.spv"
  }));
inline constexpr auto scan_exclusive_uint64_words =
  assemble_words(std::to_array<unsigned char>({
#embed "scan_exclusive_uint64.spv"
  }));

inline constexpr auto scan_subgroup_inclusive_float_words =
  assemble_words(std::to_array<unsigned char>({
#embed "scan_subgroup_inclusive_float.spv"
  }));
inline constexpr auto scan_subgroup_inclusive_int_words =
  assemble_words(std::to_array<unsigned char>({
#embed "scan_subgroup_inclusive_int.spv"
  }));
inline constexpr auto scan_subgroup_inclusive_uint_words =
  assemble_words(std::to_array<unsigned char>({
#embed "scan_subgroup_inclusive_uint.spv"
  }));
inline constexpr auto scan_subgroup_inclusive_double_words =
  assemble_words(std::to_array<unsigned char>({
#embed "scan_subgroup_inclusive_double.spv"
  }));
inline constexpr auto scan_subgroup_inclusive_int64_words =
  assemble_words(std::to_array<unsigned char>({
#embed "scan_subgroup_inclusive_int64.spv"
  }));
inline constexpr auto scan_subgroup_inclusive_uint64_words =
  assemble_words(std::to_array<unsigned char>({
#embed "scan_subgroup_inclusive_uint64.spv"
  }));
inline constexpr auto scan_subgroup_exclusive_float_words =
  assemble_words(std::to_array<unsigned char>({
#embed "scan_subgroup_exclusive_float.spv"
  }));
inline constexpr auto scan_subgroup_exclusive_int_words =
  assemble_words(std::to_array<unsigned char>({
#embed "scan_subgroup_exclusive_int.spv"
  }));
inline constexpr auto scan_subgroup_exclusive_uint_words =
  assemble_words(std::to_array<unsigned char>({
#embed "scan_subgroup_exclusive_uint.spv"
  }));
inline constexpr auto scan_subgroup_exclusive_double_words =
  assemble_words(std::to_array<unsigned char>({
#embed "scan_subgroup_exclusive_double.spv"
  }));
inline constexpr auto scan_subgroup_exclusive_int64_words =
  assemble_words(std::to_array<unsigned char>({
#embed "scan_subgroup_exclusive_int64.spv"
  }));
inline constexpr auto scan_subgroup_exclusive_uint64_words =
  assemble_words(std::to_array<unsigned char>({
#embed "scan_subgroup_exclusive_uint64.spv"
  }));

inline constexpr auto chained_scan_inclusive_float_words =
  assemble_words(std::to_array<unsigned char>({
#embed "chained_scan_inclusive_float.spv"
  }));
inline constexpr auto chained_scan_inclusive_int_words =
  assemble_words(std::to_array<unsigned char>({
#embed "chained_scan_inclusive_int.spv"
  }));
inline constexpr auto chained_scan_inclusive_uint_words =
  assemble_words(std::to_array<unsigned char>({
#embed "chained_scan_inclusive_uint.spv"
  }));
inline constexpr auto chained_scan_exclusive_float_words =
  assemble_words(std::to_array<unsigned char>({
#embed "chained_scan_exclusive_float.spv"
  }));
inline constexpr auto chained_scan_exclusive_int_words =
  assemble_words(std::to_array<unsigned char>({
#embed "chained_scan_exclusive_int.spv"
  }));
inline constexpr auto chained_scan_exclusive_uint_words =
  assemble_words(std::to_array<unsigned char>({
#embed "chained_scan_exclusive_uint.spv"
  }));

inline constexpr auto chained_scan_subgroup_inclusive_float_words =
  assemble_words(std::to_array<unsigned char>({
#embed "chained_scan_subgroup_inclusive_float.spv"
  }));
inline constexpr auto chained_scan_subgroup_inclusive_int_words =
  assemble_words(std::to_array<unsigned char>({
#embed "chained_scan_subgroup_inclusive_int.spv"
  }));
inline constexpr auto chained_scan_subgroup_inclusive_uint_words =
  assemble_words(std::to_array<unsigned char>({
#embed "chained_scan_subgroup_inclusive_uint.spv"
  }));
inline constexpr auto chained_scan_subgroup_exclusive_float_words =
  assemble_words(std::to_array<unsigned char>({
#embed "chained_scan_subgroup_exclusive_float.spv"
  }));
inline constexpr auto chained_scan_subgroup_exclusive_int_words =
  assemble_words(std::to_array<unsigned char>({
#embed "chained_scan_subgroup_exclusive_int.spv"
  }));
inline constexpr auto chained_scan_subgroup_exclusive_uint_words =
  assemble_words(std::to_array<unsigned char>({
#embed "chained_scan_subgroup_exclusive_uint.spv"
  }));

inline constexpr auto predicate_float_words =
  assemble_words(std::to_array<unsigned char>({
#embed "predicate_float.spv"
  }));
inline constexpr auto predicate_int_words =
  assemble_words(std::to_array<unsigned char>({
#embed "predicate_int.spv"
  }));
inline constexpr auto predicate_uint_words =
  assemble_words(std::to_array<unsigned char>({
#embed "predicate_uint.spv"
  }));
inline constexpr auto predicate_double_words =
  assemble_words(std::to_array<unsigned char>({
#embed "predicate_double.spv"
  }));
inline constexpr auto predicate_int64_words =
  assemble_words(std::to_array<unsigned char>({
#embed "predicate_int64.spv"
  }));
inline constexpr auto predicate_uint64_words =
  assemble_words(std::to_array<unsigned char>({
#embed "predicate_uint64.spv"
  }));

inline constexpr auto scatter_float_words =
  assemble_words(std::to_array<unsigned char>({
#embed "scatter_float.spv"
  }));
inline constexpr auto scatter_int_words =
  assemble_words(std::to_array<unsigned char>({
#embed "scatter_int.spv"
  }));
inline constexpr auto scatter_uint_words =
  assemble_words(std::to_array<unsigned char>({
#embed "scatter_uint.spv"
  }));
inline constexpr auto scatter_double_words =
  assemble_words(std::to_array<unsigned char>({
#embed "scatter_double.spv"
  }));
inline constexpr auto scatter_int64_words =
  assemble_words(std::to_array<unsigned char>({
#embed "scatter_int64.spv"
  }));
inline constexpr auto scatter_uint64_words =
  assemble_words(std::to_array<unsigned char>({
#embed "scatter_uint64.spv"
  }));

inline constexpr auto histogram_uint_words =
  assemble_words(std::to_array<unsigned char>({
#embed "histogram_uint.spv"
  }));
inline constexpr auto histogram_uint64_words =
  assemble_words(std::to_array<unsigned char>({
#embed "histogram_uint64.spv"
  }));

inline constexpr auto histogram_grid_stride_uint_words =
  assemble_words(std::to_array<unsigned char>({
#embed "histogram_grid_stride_uint.spv"
  }));
inline constexpr auto histogram_grid_stride_uint64_words =
  assemble_words(std::to_array<unsigned char>({
#embed "histogram_grid_stride_uint64.spv"
  }));

inline constexpr auto histogram_subgroup_uint_words =
  assemble_words(std::to_array<unsigned char>({
#embed "histogram_subgroup_uint.spv"
  }));
inline constexpr auto histogram_subgroup_uint64_words =
  assemble_words(std::to_array<unsigned char>({
#embed "histogram_subgroup_uint64.spv"
  }));

inline constexpr auto histogram_subgroup_grid_stride_uint_words =
  assemble_words(std::to_array<unsigned char>({
#embed "histogram_subgroup_grid_stride_uint.spv"
  }));
inline constexpr auto histogram_subgroup_grid_stride_uint64_words =
  assemble_words(std::to_array<unsigned char>({
#embed "histogram_subgroup_grid_stride_uint64.spv"
  }));

inline constexpr auto tile_histogram_uint_words =
  assemble_words(std::to_array<unsigned char>({
#embed "tile_histogram_uint.spv"
  }));
inline constexpr auto tile_histogram_uint64_words =
  assemble_words(std::to_array<unsigned char>({
#embed "tile_histogram_uint64.spv"
  }));

inline constexpr auto tile_histogram_subgroup_uint_words =
  assemble_words(std::to_array<unsigned char>({
#embed "tile_histogram_subgroup_uint.spv"
  }));
inline constexpr auto tile_histogram_subgroup_uint64_words =
  assemble_words(std::to_array<unsigned char>({
#embed "tile_histogram_subgroup_uint64.spv"
  }));

inline constexpr auto stable_scatter_uint_words =
  assemble_words(std::to_array<unsigned char>({
#embed "stable_scatter_uint.spv"
  }));
inline constexpr auto stable_scatter_uint64_words =
  assemble_words(std::to_array<unsigned char>({
#embed "stable_scatter_uint64.spv"
  }));

inline constexpr auto stable_scatter_subgroup_uint_words =
  assemble_words(std::to_array<unsigned char>({
#embed "stable_scatter_subgroup_uint.spv"
  }));
inline constexpr auto stable_scatter_subgroup_uint64_words =
  assemble_words(std::to_array<unsigned char>({
#embed "stable_scatter_subgroup_uint64.spv"
  }));

inline constexpr auto compact_float_words =
  assemble_words(std::to_array<unsigned char>({
#embed "compact_float.spv"
  }));
inline constexpr auto compact_int_words =
  assemble_words(std::to_array<unsigned char>({
#embed "compact_int.spv"
  }));
inline constexpr auto compact_uint_words =
  assemble_words(std::to_array<unsigned char>({
#embed "compact_uint.spv"
  }));
inline constexpr auto compact_double_words =
  assemble_words(std::to_array<unsigned char>({
#embed "compact_double.spv"
  }));
inline constexpr auto compact_int64_words =
  assemble_words(std::to_array<unsigned char>({
#embed "compact_int64.spv"
  }));
inline constexpr auto compact_uint64_words =
  assemble_words(std::to_array<unsigned char>({
#embed "compact_uint64.spv"
  }));

inline constexpr auto compact_subgroup_float_words =
  assemble_words(std::to_array<unsigned char>({
#embed "compact_subgroup_float.spv"
  }));
inline constexpr auto compact_subgroup_int_words =
  assemble_words(std::to_array<unsigned char>({
#embed "compact_subgroup_int.spv"
  }));
inline constexpr auto compact_subgroup_uint_words =
  assemble_words(std::to_array<unsigned char>({
#embed "compact_subgroup_uint.spv"
  }));
inline constexpr auto compact_subgroup_double_words =
  assemble_words(std::to_array<unsigned char>({
#embed "compact_subgroup_double.spv"
  }));
inline constexpr auto compact_subgroup_int64_words =
  assemble_words(std::to_array<unsigned char>({
#embed "compact_subgroup_int64.spv"
  }));
inline constexpr auto compact_subgroup_uint64_words =
  assemble_words(std::to_array<unsigned char>({
#embed "compact_subgroup_uint64.spv"
  }));

inline constexpr auto stencil_float_words =
  assemble_words(std::to_array<unsigned char>({
#embed "stencil_float.spv"
  }));

inline constexpr auto contract_float_words =
  assemble_words(std::to_array<unsigned char>({
#embed "contract_float.spv"
  }));

inline constexpr auto contract_cooperative_words =
  assemble_words(std::to_array<unsigned char>({
#embed "contract_cooperative.spv"
  }));

inline constexpr auto contract_epilogue_words =
  assemble_words(std::to_array<unsigned char>({
#embed "contract_epilogue.spv"
  }));

inline constexpr auto contract_cooperative_epilogue_words =
  assemble_words(std::to_array<unsigned char>({
#embed "contract_cooperative_epilogue.spv"
  }));

inline constexpr auto contract_cooperative_per_element_epilogue_words =
  assemble_words(std::to_array<unsigned char>({
#embed "contract_cooperative_per_element_epilogue.spv"
  }));

#if defined(__clang__)
  #pragma clang diagnostic pop
#endif

export enum class scan_mode : std::uint8_t
{
  inclusive,
  exclusive,
};

} // namespace fiat
