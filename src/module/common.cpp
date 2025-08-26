#include <map>
#include <SurrealityCV/module/common.hpp>

std::shared_ptr<scv::Module> scv::Module::create(const std::string& type, const std::string& json_config) {
    auto& factory_map = getFactoryMap();
    auto it = factory_map.find(type);
    return (it != factory_map.end()) ? it->second(json_config) : nullptr;
}


std::map<std::string, std::shared_ptr<scv::Module>(*)(const std::string&)>& scv::Module::getFactoryMap() {
    static std::map<std::string, std::shared_ptr<scv::Module>(*)(const std::string&)> factory_map;
    return factory_map;
}

std::vector<std::string> scv::Module::getAvailableModules() {
    static std::vector<std::string> modules;
    if (modules.size() == 0) {
        auto fm = getFactoryMap();
        for (auto const& entry : fm) {
            modules.push_back(entry.first);
        }
    }
    return modules;
}