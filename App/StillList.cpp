#include "App/StillList.h"

#include "App/Output.h"

#include <eacp/Core/App/Args.h>
#include <eacp/Core/Utils/Console.h>
#include <eacp/Core/Utils/Files.h>
#include <eacp/Core/Utils/Format.h>
#include <eacp/Core/Utils/Strings.h>
#include <eacp/Core/Utils/Time.h>

#include <cmath>
#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace Avenger
{
namespace Strings = eacp::Strings;

namespace
{
struct ListLine
{
    int number = 0;
    std::string text;
};

std::vector<ListLine> readList(const eacp::FilePath& path)
{
    if (!eacp::Files::isFile(path))
        throw std::runtime_error(
            Strings::format("there is no list of stills {}", path.str()));

    auto lines = std::vector<ListLine> {};
    auto number = 0;

    for (const auto& line: Strings::split(eacp::Files::readFile(path), '\n'))
    {
        ++number;
        auto text = Strings::trim(line);

        if (!text.empty() && text.front() != '#')
            lines.push_back({number, text});
    }

    if (lines.empty())
        throw std::runtime_error(
            Strings::format("{} lists no stills", path.str()));

    return lines;
}

eacp::Vector<std::string> wordsOf(const std::string& text)
{
    auto words = eacp::Vector<std::string> {};
    auto stream = std::istringstream {text};
    auto word = std::string {};

    while (stream >> std::quoted(word))
        words.add(word);

    return words;
}

StillRequest parseStill(const std::string& text, const StillRequest& defaults)
{
    auto request = defaults;
    auto cli = eacp::Args::Parser {"--stills"};
    cli.positional(request.output, "output").required();
    addStillOptions(cli, request);

    auto result = cli.parse(wordsOf(text));

    if (result.help)
        throw std::invalid_argument("--help does not go in a list");

    if (!result.ok)
        throw std::invalid_argument(result.error);

    return request;
}

void saveAll(const std::vector<ListLine>& lines, const StillRequest& defaults)
{
    auto pictures = StillPictures {};
    auto failed = 0;

    for (const auto& line: lines)
        try
        {
            auto watch = eacp::Time::Stopwatch {};
            auto request = parseStill(line.text, defaults);
            pictures.save(request);
            eacp::Console::print(
                Strings::format("Avenger3D: {}: {} ms",
                                request.output.str(),
                                std::lround(watch.elapsedMilliseconds())));
        }
        catch (const std::exception& error)
        {
            ++failed;
            eacp::Console::printError(Strings::format(
                "Avenger3D: line {}: {}", line.number, error.what()));
        }

    if (failed > 0)
        throw std::runtime_error(
            Strings::format("{} of {} stills failed", failed, lines.size()));
}
} // namespace

int saveStills(const eacp::FilePath& list, const StillRequest& defaults)
{
    return exitCodeOf([&] { saveAll(readList(list), defaults); });
}
} // namespace Avenger
