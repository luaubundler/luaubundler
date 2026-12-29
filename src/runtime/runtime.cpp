#include "runtime.hpp"

std::string RuntimeCode() {
	return R"(
        local LBN_NIL     = {}; 
        local LBN_MODULES = {}; 
        local LBN_CACHE   = {};
        local LBN_REQUIRE = setmetatable({}, {
            __call = function (this, module) 
                local cached = LBN_CACHE[module]
                if cached ~= nil then 
                    if cached == LBN_NIL then return nil; end 

                    return cached
                end 

                local mod = LBN_MODULES[module];
                if not mod then
                    if LBN_DEBUG then
                        error("Missing module " .. module)                 
                    end 

                    return nil; 
                end 

                LBN_CACHE[module] = true; 
                local res = mod();
                if res == nil then 
                    LBN_CACHE[module] = LBN_NIL 
                else 
                    LBN_CACHE[module] = res; 
                end

                return res; 
            end 
        });
	)";
}