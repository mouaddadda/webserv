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
  std::string currentFilePath; // TODO : remove  ;  this one can be removed no need  for it
  bool isUploading;            // TODO : remove :  this one   no need  for it  if  we  dont use  it in future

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

  bool getIsUploading() const;
  const std::string &getCurrentFilePath() const;
};
