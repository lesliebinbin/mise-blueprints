import std;
import app.renderer;

int main(int argc, char **argv)
{
	try
	{
		const bool oneFrame = argc == 2 && std::string_view(argv[1]) == "--one-frame";
		if (argc > 1 && !oneFrame)
			throw std::invalid_argument("Expected no arguments or --one-frame");
		app::run(oneFrame);
		return 0;
	}
	catch (const std::exception &error)
	{
		std::println(std::cerr, "{}", error.what());
		return 1;
	}
}
