#include "repository.h"

#include <filesystem>
#include <fstream>
#include <optional>
#include <stdexcept>

#include "config.h"

GitRepository::GitRepository(const std::filesystem::path &path) : worktree_(path), gitdir_(path / ".git") {}

GitRepository GitRepository::repo_init(const std::filesystem::path &path) {
  if (std::filesystem::exists(path / ".git")) { return GitRepository::repo_open(path); }

  if (std::filesystem::exists(path) && !std::filesystem::is_directory(path)) {
    throw std::runtime_error("fatal: cannot initialize repository at '" + path.string() + "': Not a directory");
  }

  GitRepository repo(path);

  std::filesystem::create_directories(repo.worktree_);
  std::filesystem::create_directories(repo.gitdir_);
  std::filesystem::create_directories(repo.gitdir_ / "objects");
  std::filesystem::create_directories(repo.gitdir_ / "refs/heads");

  std::ofstream(repo.git_file_path("HEAD", true)) << "ref: refs/heads/main\n";

  std::ofstream(repo.git_file_path("config", true)) << repo.config_.repo_default_config() << "\n";

  return repo;
}

GitRepository GitRepository::repo_open(const std::filesystem::path &path) {
  GitRepository repo(path);

  if (!std::filesystem::is_directory(repo.gitdir_)) {
    throw std::runtime_error("fatal: not a git repository: " + path.string());
  }

  repo.load_config(false);
  repo.repo_validate(false);

  return repo;
}

std::optional<GitRepository> GitRepository::repo_find(const std::filesystem::path &path) {
  std::filesystem::path current = path;

  while (true) {
    if (std::filesystem::is_directory(current / ".git")) { return GitRepository::repo_open(current); }

    if (current == current.root_path()) { return std::nullopt; }

    current = current.parent_path();
  }
}

std::filesystem::path GitRepository::git_file_path(const std::filesystem::path &path, bool mkdir) const {
  auto full = gitdir_ / path;

  if (mkdir) {
    std::filesystem::create_directories(full.parent_path());
  } else {
    if (!std::filesystem::exists(full.parent_path())) {
      throw std::runtime_error("fatal: missing directory for file '" + full.string() + "'");
    }
  }

  return full;
}

std::filesystem::path GitRepository::git_dir_path(const std::filesystem::path &path, bool mkdir) const {
  auto full = gitdir_ / path;

  if (!std::filesystem::exists(full)) {
    if (!mkdir) { throw std::runtime_error("fatal: missing directory: '" + full.string() + "'"); }
    std::filesystem::create_directories(full);
  }
  return full;
}

void GitRepository::load_config(bool force) {
  auto config = git_file_path("config");

  if (std::filesystem::exists(config)) {
    config_.load(config);
  } else if (!force) {
    throw std::runtime_error("fatal: missing config file: '" + config.string() + "'");
  }
}

void GitRepository::repo_validate(bool force) {
  if (force) return;

  std::string version = config_.get("core", "repositoryformatversion");

  if (version != "0") {
    throw std::runtime_error("fatal: unsupported repository format version '" + version + "' in config");
  }
}