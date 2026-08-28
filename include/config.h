#ifndef CONFIG_H
#define CONFIG_H

#include <filesystem>
#include <map>
#include <string>

class Config {
 public:
  void clear() noexcept;
  void load(const std::filesystem::path& configFile);
  std::string get(const std::string& section, const std::string& key) const;
  std::string get_configData() const;
  std::string repo_default_config();

 private:
  std::map<std::string, std::map<std::string, std::string>> config_data_;
};
#endif