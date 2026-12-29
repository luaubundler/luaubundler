#include <nlohmann/json.hpp>
#include <optional>

#include "./string.hpp"
namespace utils {
	namespace json {
		using json = nlohmann::json; 

		std::optional<std::string> ProcessJSON(const json& data) {
			switch (data.type()) {
				case json::value_t::number_integer:
				case json::value_t::number_float:
				case json::value_t::boolean:
				case json::value_t::number_unsigned:
					return data.dump();

				case json::value_t::string:
					return utils::string::escape(data.get<std::string>());

				case json::value_t::object: {
					std::string obj = "{";
					
					for (const auto& [key, value] : data.items()) {
						const auto result = ProcessJSON(value);

						if (!result)
							return std::nullopt;

						obj += "\n\t[" + utils::string::escape(key) + "] = " + *result + ",";
					}

					return obj + "\n}";
				}

				case json::value_t::array: {
					std::string arr = "{";

					for (const auto& item : data) {
						const auto result = ProcessJSON(item);

						if (!result)
							return std::nullopt;

						arr += *result + ",";
					}

					return arr + "\n}";
				}

				case json::value_t::null: 
					return "nil"; 
			}

			return std::nullopt;
		}
	}
}