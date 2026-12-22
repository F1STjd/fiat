import std;
import fiat;

namespace
{

constexpr auto words =
  fiat::compile<float>(fiat::zip_transform(std::cw<2UZ>, fiat::plus {}));

} // namespace

auto
main() -> int
{
  return fiat::write_spirv(
           std::filesystem::path {FIAT_SPV_OUTPUT_DIR} / "zip_transform.spv",
           words)
           ? 0
           : 1;
}
