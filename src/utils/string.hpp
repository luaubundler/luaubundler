#ifndef STRING_HPP 
#define STRING_HPP 

#include <string>
#include <iomanip>
#include <sstream>

namespace utils {
	namespace string {
		inline std::string escape(const std::string& string) {
			std::ostringstream output;
			output << '"';

			for (unsigned char character : string) {
				switch (character) {
				case '"': output << "\\\""; break;
				case '\\': output << "\\\\"; break;
				case '\n': output << "\\n"; break;
				case '\r': output << "\\r"; break;
				case '\t': output << "\\t"; break;
				case '\b': output << "\\b"; break;
				case '\f': output << "\\f"; break;

				default:
					if (character < 32 || character == 127) {
						output << '\\' << std::setw(3) << std::setfill('0') << static_cast<int>(character);
					}
					else {
						output << static_cast<char>(character);
					}
				}
			}

			output << '"';
			return output.str();
		}
	}
}
#endif 