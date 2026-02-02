#include <iostream>
#include <nlohmann/json.hpp>
#include <filesystem>
#include <fstream>
#include <tuple>
#include <map>
#include <optional>

using confType = std::tuple<std::string, uint8_t, uint8_t, uint8_t>;
using InfoType = std::optional<std::tuple<uint8_t, uint8_t, std::map<confType, bool>>>;

int setConfigToFile(const InfoType &totalInfo, const InfoType &eachInfo)
{
    nlohmann::json data;
    std::map<std::string, InfoType> configData = {
        {"total", totalInfo},
        {"each", eachInfo}};

    for (const auto &[key, info] : configData)
    {
        const auto &[command, length, confMap] = *info;
        nlohmann::json configJson;
        configJson["command"] = command;
        configJson["length"] = length;

        nlohmann::json byteJson;
        for (const auto &[conf, assert] : confMap)
        {
            const auto &[describe, byte, bit, valid] = conf;
            nlohmann::json bitJson;
            bitJson["describe"] = describe;
            bitJson["valid"] = valid;
            bitJson["assert"] = assert;

            byteJson[std::to_string(byte)][std::to_string(bit)] = bitJson;
        }
        configJson["byte"] = byteJson;
        data[key] = configJson;
    }

    std::ofstream ofs("xx1.json");
    if (!ofs.is_open())
    {
        std::cout << "Failed to open configuration file for writing!" << std::endl;
        return -1;
    }
    ofs << data.dump(4);
    ofs.close();
    return 0;
}

int getConfigValue(const nlohmann::json &data, InfoType &info)
{
    try
    {
        if (!data.contains("command") || !data.contains("length") || !data.contains("byte"))
        {
            std::cout << "Missing required fields in configuration!" << std::endl;
            return -1;
        }

        InfoType tmp = std::make_tuple(0, 0, std::map<confType, bool>{});
        auto &[command, length, confMap] = *tmp;
        command = data["command"].get<uint8_t>();
        length = data["length"].get<uint8_t>();

        auto byteData = data["byte"];
        for (auto byteItem = byteData.begin(); byteItem != byteData.end(); ++byteItem)
        {
            uint8_t byte = std::stoi(byteItem.key(), nullptr);
            auto bitData = byteItem.value();

            for (auto bitItem = bitData.begin(); bitItem != bitData.end(); ++bitItem)
            {
                uint8_t bit = std::stoi(bitItem.key(), nullptr);
                auto value = bitItem.value();

                if (!value.contains("describe"))
                {
                    std::cout << "Missing fields in byte configuration!" << std::endl;
                    return -1;
                }

                std::string describe = value["describe"].get<std::string>();

                uint8_t valid = 0;
                if (value.contains("valid"))
                {
                    valid = value["valid"].get<uint8_t>();
                }

                bool assert = false;
                if (value.contains("assert"))
                {
                    assert = value["assert"].get<bool>();
                }

                confType conf = std::make_tuple(describe, byte, bit, valid);
                confMap[conf] = assert;
            }
        }

        info = std::move(tmp);
        return 0;
    }
    catch (const std::exception &e)
    {
        std::cout << "Error processing configuration data: " << e.what() << std::endl;
    }

    return -1;
}

int main()
{
    if (!std::filesystem::exists("xx.json"))
    {
        std::cout << "Configuration file not found!" << std::endl;
        return 1;
    }

    std::ifstream ifs("xx.json");
    if (!ifs.is_open())
    {
        std::cout << "Failed to open configuration file!" << std::endl;
        return 1;
    }

    nlohmann::json data;
    try
    {
        data = nlohmann::json::parse(ifs, nullptr, false);
        if (data.is_discarded())
        {
            std::cout << "Invalid JSON format in configuration file!" << std::endl;
            return 1;
        }
    }
    catch (const std::exception &e)
    {
        std::cout << "Error parsing JSON: " << e.what() << std::endl;
        return 1;
    }

    ifs.close();

    InfoType totalInfo;
    InfoType eachInfo;

    if (data.contains("total"))
    {

        std::cout << "Processing total configuration..." << std::endl;
        int value = getConfigValue(data["total"], totalInfo);
        std::cout << "Total configuration value: " << value << std::endl;

        if (!totalInfo.has_value())
        {
            std::cout << "Total configuration is empty!" << std::endl;
            return 1;
        }

        auto &[totalCommand, totalLength, totalConfMap] = *totalInfo;
        std::cout << "Total command: " << static_cast<int>(totalCommand) << ", length: " << static_cast<int>(totalLength) << std::endl;
        for (const auto &[conf, assert] : totalConfMap)
        {
            auto &[describe, byte, bit, valid] = conf;
            std::cout << "Describe: " << describe << ", Byte: " << static_cast<int>(byte)
                      << ", Bit: " << static_cast<int>(bit) << ", Valid: " << static_cast<int>(valid)
                      << ", Assert: " << (assert ? "true" : "false") << std::endl;
        }

        totalCommand = 0xDD;
    }

    if (data.contains("each"))
    {

        std::cout << "Processing each configuration..." << std::endl;
        int value = getConfigValue(data["each"], eachInfo);
        std::cout << "Each configuration value: " << value << std::endl;

        if (!eachInfo.has_value())
        {
            std::cout << "Each configuration is empty!" << std::endl;
            return 1;
        }
        auto &[eachCommand, eachLength, eachConfMap] = *eachInfo;
        std::cout << "Each command: " << static_cast<int>(eachCommand) << ", length: " << static_cast<int>(eachLength) << std::endl;
        for (const auto &[conf, assert] : eachConfMap)
        {
            auto &[describe, byte, bit, valid] = conf;
            std::cout << "Describe: " << describe << ", Byte: " << static_cast<int>(byte)
                      << ", Bit: " << static_cast<int>(bit) << ", Valid: " << static_cast<int>(valid)
                      << ", Assert: " << (assert ? "true" : "false") << std::endl;
        }
        eachCommand = 0xEE;
    }

    setConfigToFile(totalInfo, eachInfo);

    return 0;
}
