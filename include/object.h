#ifndef OBJECT_H
#define OBJECT_H

#include <cstddef>
#include <filesystem>
#include <memory>
#include <string>

#include "repository.h"

namespace fs = std::filesystem;

class GitObject {
 public:
  GitObject(const GitRepository& repo, const std::string& data = "");
  virtual std::string serialize() const = 0;
  virtual void deserialize(const std::string& data) = 0;
  std::string get_type() const;
  size_t get_size() const;
  std::string get_content() const;

 protected:
  const GitRepository* repo;
  std::string fmt;
  size_t size;
  std::string content;
};

std::string find_object(const GitRepository& repo, const std::string& sha);
std::shared_ptr<GitObject> read_object(const GitRepository& repo, const std::string& sha);
std::string write_object(const GitRepository& repo, const GitObject& obj);
std::string hash_object(const GitRepository& repo, const std::string& data, const std::string& fmt, bool write);

#endif  // OBJECT_H