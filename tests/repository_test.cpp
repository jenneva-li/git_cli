#include "repository.h"

#include <gtest/gtest.h>

#include <chrono>
#include <filesystem>
#include <fstream>
#include <string>

class RepositoryTest : public ::testing::Test {
 protected:
  std::filesystem::path test_root;

  void SetUp() override {
    auto now = std::chrono::high_resolution_clock::now().time_since_epoch().count();
    test_root = std::filesystem::temp_directory_path() / ("git_cli_tests_" + std::to_string(now));
    std::filesystem::create_directories(test_root);
  }

  void TearDown() override { std::filesystem::remove_all(test_root); }

  std::filesystem::path create_dir(const std::string &name) {
    std::filesystem::path dir = test_root / name;
    std::filesystem::create_directories(dir);
    return dir;
  }

  static std::string read_first_line(const std::filesystem::path &path) {
    std::ifstream in(path);
    std::string line;
    std::getline(in, line);
    return line;
  }

  static void write_file(const std::filesystem::path &path, const std::string &content) {
    std::ofstream out(path);
    out << content;
  }
};

TEST_F(RepositoryTest, RepoInitCreatesGitRepoStructure) {
  std::filesystem::path dir = create_dir("init_repo");

  GitRepository repo = GitRepository::repo_init(dir);

  EXPECT_TRUE(std::filesystem::is_directory(dir));
  EXPECT_TRUE(std::filesystem::is_directory(dir / ".git"));
  EXPECT_TRUE(std::filesystem::is_directory(dir / ".git/objects"));
  EXPECT_TRUE(std::filesystem::is_directory(dir / ".git/refs/heads"));

  EXPECT_TRUE(std::filesystem::exists(dir / ".git/HEAD"));
  EXPECT_TRUE(std::filesystem::exists(dir / ".git/config"));

  EXPECT_EQ(read_first_line(dir / ".git/HEAD"), "ref: refs/heads/main");
}

TEST_F(RepositoryTest, RepoInitMultipleInitsAreIdempotent) {
  auto dir = create_dir("multiple_init");

  GitRepository repo1 = GitRepository::repo_init(dir);

  auto head_path = dir / ".git/HEAD";
  auto config_path = dir / ".git/config";

  auto head_content_1 = read_first_line(head_path);
  auto config_content_1 = read_first_line(config_path);

  auto head_time_1 = std::filesystem::last_write_time(head_path);
  auto config_time_1 = std::filesystem::last_write_time(config_path);

  auto gitdir_1 = repo1.get_gitdir();
  auto worktree_1 = repo1.get_worktree();

  GitRepository repo2 = GitRepository::repo_init(dir);

  auto head_content_2 = read_first_line(head_path);
  auto config_content_2 = read_first_line(config_path);

  auto head_time_2 = std::filesystem::last_write_time(head_path);
  auto config_time_2 = std::filesystem::last_write_time(config_path);

  auto gitdir_2 = repo2.get_gitdir();
  auto worktree_2 = repo2.get_worktree();

  EXPECT_EQ(head_content_1, head_content_2);
  EXPECT_EQ(config_content_1, config_content_2);

  EXPECT_EQ(head_time_1, head_time_2);
  EXPECT_EQ(config_time_1, config_time_2);

  EXPECT_EQ(gitdir_1, gitdir_2);
  EXPECT_EQ(worktree_1, worktree_2);

  EXPECT_TRUE(std::filesystem::is_directory(dir / ".git"));
  EXPECT_TRUE(std::filesystem::is_directory(dir / ".git/objects"));
  EXPECT_TRUE(std::filesystem::is_directory(dir / ".git/refs/heads"));
}

TEST_F(RepositoryTest, RepoInitNonDirectoryThrowsError) {
  std::filesystem::path file_path = test_root / "not_a_dir";

  write_file(file_path, "data");

  EXPECT_THROW(GitRepository::repo_init(file_path), std::runtime_error);
}

TEST_F(RepositoryTest, RepoOpenNoGitDirThrowsError) {
  std::filesystem::path dir = create_dir("no_git");

  EXPECT_THROW(GitRepository::repo_open(dir), std::runtime_error);
}

TEST_F(RepositoryTest, RepoOpenReturnsValidRepo) {
  auto dir = create_dir("open_valid");

  GitRepository::repo_init(dir);

  auto repo = GitRepository::repo_open(dir);

  EXPECT_EQ(repo.get_worktree(), dir);
  EXPECT_EQ(repo.get_gitdir(), dir / ".git");
}

TEST_F(RepositoryTest, RepoOpenBadFormatVersionThrowsError) {
  std::filesystem::path dir = create_dir("bad_format");

  GitRepository::repo_init(dir);

  write_file(dir / ".git/config",
             "[core]\n"
             "repositoryformatversion = 1\n");

  EXPECT_THROW(GitRepository::repo_open(dir), std::runtime_error);
}

TEST_F(RepositoryTest, RepoOpenMissingConfigThrowsError) {
  std::filesystem::path dir = create_dir("missing_config");

  GitRepository::repo_init(dir);

  std::filesystem::remove(dir / ".git/config");

  EXPECT_THROW(GitRepository::repo_open(dir), std::runtime_error);
}

TEST_F(RepositoryTest, RepoFindLocatesGitRepo) {
  std::filesystem::path root = create_dir("find_root");

  GitRepository::repo_init(root);

  std::filesystem::path nested = root / "a" / "b" / "c";
  std::filesystem::create_directories(nested);

  auto repo = GitRepository::repo_find(nested);
  ASSERT_TRUE(repo) << "Expected repo_find to locate repo";

  EXPECT_EQ(repo->get_worktree(), root);
  EXPECT_EQ(repo->get_gitdir(), root / ".git");
}

TEST_F(RepositoryTest, RepoFindNoRepoReturnsNullopt) {
  std::filesystem::path dir = create_dir("find_none");

  auto repo = GitRepository::repo_find(dir);

  EXPECT_FALSE(repo.has_value());
}

TEST_F(RepositoryTest, RepoFileMkdirCreatesParents) {
  std::filesystem::path dir = create_dir("file_mkdir");

  GitRepository repo = GitRepository::repo_init(dir);

  std::filesystem::path path = repo.git_file_path("refs/heads/test", true);

  EXPECT_TRUE(std::filesystem::exists(path.parent_path()));
  EXPECT_EQ(path, dir / ".git/refs/heads/test");
}

TEST_F(RepositoryTest, RepoDirMkdirFalseThrowsError) {
  std::filesystem::path dir = create_dir("dir_no_mkdir");

  GitRepository repo = GitRepository::repo_init(dir);

  EXPECT_THROW(repo.git_dir_path("missing/dir", false), std::runtime_error);
}