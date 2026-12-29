#ifndef TIME_HPP 
#define TIME_HPP 

#include <chrono>
namespace utils {
	namespace time {
		inline const std::string format(const std::chrono::system_clock::time_point point) {
			std::tm Time;

			const std::time_t res = std::chrono::system_clock::to_time_t(point);
			localtime_s(&Time, &res);

			std::ostringstream stream;
			stream << std::put_time(&Time, "%d-%m-%Y %H:%M:%S %z");

			return stream.str(); 
		}
	}
}

#endif 