#ifndef REPOSITORY_H
#define REPOSITORY_H

#include <filesystem>
#include <optional>
#include <string>

#include "config.h"

class GitRepository {
 public:
  static GitRepository repo_init(const std::filesystem::path &path);
  static GitRepository repo_open(const std::filesystem::path &path);
  static std::optional<GitRepository> repo_find(const std::filesystem::path &path);

  const std::filesystem::path &get_worktree() const { return worktree_; }
  const std::filesystem::path &get_gitdir() const { return gitdir_; }

  std::filesystem::path git_file_path(const std::filesystem::path &path, bool mkdir = false) const;
  std::filesystem::path git_dir_path(const std::filesystem::path &path, bool mkdir = false) const;

  ConfigParser &get_config() { return config_; }

 private:
  GitRepository(const std::filesystem::path &path);

  void load_config(bool force);
  void repo_validate(bool force);

 private:
  std::filesystem::path worktree_;
  std::filesystem::path gitdir_;
  ConfigParser config_;
};

#endif