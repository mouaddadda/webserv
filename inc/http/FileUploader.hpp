#pragma once

#include <string>
#include <fstream>
#include <sstream>
#include <ctime>
#include <iostream>

class FileUploader
{
private:
  std::ofstream file;
  std::string currentFilePath;

public:
  FileUploader();
  ~FileUploader();
  FileUploader(const FileUploader &other);
  FileUploader &operator=(const FileUploader &other);

  bool openFile(const std::string &path);
  void writeData(const char *data, size_t length);
  void closeFile();
  void deleteFile();

  static std::string extractExtension(const std::string &contentType);
  static std::string buildUniquePath(const std::string &dir, std::string fileName, const std::string &fileExtension);

  const std::string &getCurrentFilePath() const;
};
