#include <cstdio>
#include <regex>
#include <string>
#include <optional>
#include <vector>


struct engineOption {
    std::string name;
    float value;
};

struct engineConfig {
    std::vector<engineOption> options = {{"PhaseWeightPawn", 0.0}};
};

struct testConfig {
    const std::string& engine1Path = "../build/astral-mind";
    const engineConfig& engine1Config {};
    const std::string& engine2Path = "../build/astral-mind";
    const engineConfig& engine2Config {};
    const std::string& lichessDbPath = "./lichess_db_parsed.epd";
    const std::string& tc = "10+0.1";
    const int cpuThreads = 16;
    const int rounds = 10958;
};

// This function returns the Elo of engine1 relative to engine2
inline std::optional<double> testELODiff(const testConfig& config = {})  {
    std::string command = "./fastchess -concurrency " + std::to_string(config.cpuThreads) +
                          " -rounds " + std::to_string(config.rounds) + " -repeat -reverse "
    ;

    command += "-engine cmd=" + config.engine1Path + " proto=uci ";

    for (const auto& option: config.engine1Config.options) {
        command += "option." + option.name + "=" + std::to_string(option.value) + " ";
    }

    command += "-engine cmd=" + config.engine2Path + " proto=uci ";

    for (const auto& option: config.engine2Config.options) {
        command += "option." + option.name + "=" + std::to_string(option.value) + " ";
    }

    command += "-each tc=" + config.tc + " -openings file=" + config.lichessDbPath + " format=epd order=sequential -srand 42";

    FILE* fp = popen(command.c_str(), "r");

    if (!fp) return std::nullopt;

    std::string output;
    char buffer[4096];

    while (std::fgets(buffer, 4096, fp)) {
        output += buffer;
    }

    int status = pclose(fp);

    if (status != 0) return std::nullopt;

    std::regex eloRegex("[^n]Elo: ([^ ]*) ");

    std::sregex_iterator it(output.begin(), output.end(), eloRegex);
    std::sregex_iterator end;

    double eloDiff;

    for (; it != end; ++it)
        eloDiff = std::stod((*it)[1]);

    return eloDiff;
}