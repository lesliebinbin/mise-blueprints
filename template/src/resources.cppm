export module app.resources;
import std;

// A SPIR-V module is a sequence of 32-bit words, not a text file.
export namespace app
{
std::vector<std::uint32_t> loadShader()
{
	const auto    directory = std::filesystem::read_symlink("/proc/self/exe").parent_path();
	const auto    path      = directory / "shaders/slang.spv";
	std::ifstream input(path, std::ios::binary | std::ios::ate);
	if (!input)
		throw std::runtime_error("Cannot open " + path.string());
	const std::streamoff size = input.tellg();
	if (size < 20 || size % 4 != 0)
		throw std::runtime_error("Invalid SPIR-V size: " + path.string());
	std::vector<std::uint32_t> words(size / 4);
	input.seekg(0);
	if (!input.read(reinterpret_cast<char *>(words.data()), size) || words.front() != 0x07230203)
		throw std::runtime_error("Invalid SPIR-V: " + path.string());
	return words;
}
}        // namespace app
