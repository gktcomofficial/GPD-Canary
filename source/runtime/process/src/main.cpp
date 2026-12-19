#include <nlohmann/json.hpp>

#include <iostream>
#include <string>

using json = nlohmann::json;

namespace
{
    constexpr int ProtocolVersion = 1;

    constexpr const char* ProcessName = "Göktürk Process";
    constexpr const char* ProcessVersion = "0.1.0";

    json handleRequest(const json& request)
    {
        json response;

        response["protocol_version"] = ProtocolVersion;
        response["request_id"] = nullptr;
        response["ok"] = false;

        if (!request.is_object())
        {
            response["error"] = "Request must be a JSON object.";
            return response;
        }

        if (request.contains("request_id") &&
            request["request_id"].is_string())
        {
            response["request_id"] = request["request_id"];
        }

        if (!request.contains("protocol_version") ||
            !request["protocol_version"].is_number_integer() ||
            request["protocol_version"] != ProtocolVersion)
        {
            response["error"] = "Unsupported protocol version.";
            return response;
        }

        if (!request.contains("command") ||
            !request["command"].is_string())
        {
            response["error"] = "Missing or invalid command.";
            return response;
        }

        if (request["command"] == "ping")
        {
            response["ok"] = true;
            response["process"] = ProcessName;
            response["version"] = ProcessVersion;
            response["message"] = "Process is ready.";
            return response;
        }

        response["error"] = "Unknown command.";
        return response;
    }
}

int main()
{
    std::string line;

    while (std::getline(std::cin, line))
    {
        try
        {
            const json request = json::parse(line);
            const json response = handleRequest(request);

            std::cout << response.dump() << '\n' << std::flush;
        }
        catch (const json::exception&)
        {
            const json response = {
                {"protocol_version", ProtocolVersion},
                {"request_id", nullptr},
                {"ok", false},
                {"error", "Invalid JSON request."}
            };

            std::cout << response.dump() << '\n' << std::flush;
        }
    }

    return 0;
}
