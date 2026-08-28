#include "config.h"

#include <filesystem>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>

void Config::clear() noexcept {
  config_data_.clear();
}

void Config::load(const std::filesystem::path& configFile) {
  std::ifstream cf(configFile);
  if (!cf) { throw std::runtime_error("Error opening config file."); }
  std::string line, section;
  while (std::getline(cf, line)) {
    if (line.empty() || line[0] == '#' || line[0] == ';') continue;

    if (line.front() == '[' && line.back() == ']') { section = line.substr(1, line.size() - 2); }

    if (line.find('=') != std::string::npos) {
      std::string key = line.substr(0, line.find('='));
      std::string value = line.substr(line.find('=') + 1);
      config_data_[section][key] = value;
    }
  }
}
std::string Config::get(const std::string& section, const std::string& key) const {
  auto outer = config_data_.find(section);
  if (outer != config_data_.end()) {
    auto inner = outer->second.find(key);
    if (inner != outer->second.end()) { return inner->second; }
  }
  throw std::runtime_error("Key not found");
  return "";
}
std::string Config::repo_default_config() {
  config_data_["core"];
  config_data_["core"]["repositoryformatversion"] = "0";
  config_data_["core"]["filemode"] = "false";
  config_data_["core"]["bare"] = "false";
  return get_configData();
}

std::string Config::get_configData() const {
  std::ostringstream oss;
  for (const auto& section : config_data_) {
    oss << "[" << section.first << "]\n";
    for (const auto& [key, value] : section.second) { oss << key << "=" << value << "\n"; }
  }
  return oss.str();
}