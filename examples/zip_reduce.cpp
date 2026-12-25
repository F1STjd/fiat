import std;
import fiat;

namespace
{

constexpr auto float_words = fiat::compile<float>(
  fiat::zip_transform(std::cw<2UZ>, fiat::multiplies {}) |
  fiat::reduce(fiat::plus {}, 0.0F));
constexpr auto uint64_words = fiat::compile<std::uint64_t>(
  fiat::zip_transform(std::cw<2UZ>, fiat::multiplies {}) |
  fiat::reduce(fiat::plus {}, std::uint64_t {0}));

} // namespace

auto
main() -> int
{
  const auto output = std::filesystem::path {FIAT_SPV_OUTPUT_DIR};
  const bool written =
    fiat::write_spirv(output / "zip_reduce_float.spv", float_words) &&
    fiat::write_spirv(output / "zip_reduce_uint64.spv", uint64_words);

  return written ? 0 : 1;
}
