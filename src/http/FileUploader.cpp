#include "FileUploader.hpp"

FileUploader::FileUploader()
{
}

FileUploader::~FileUploader()
{
}

FileUploader::FileUploader(const FileUploader &other) : currentFilePath(other.currentFilePath)
{
}

FileUploader &FileUploader::operator=(const FileUploader &other)
{
  if (this != &other)
  {
    currentFilePath = other.currentFilePath;
  }
  return *this;
}

bool FileUploader::openFile(const std::string &path)
{
  if (file.is_open())
    return true;

  currentFilePath = path;

  file.open(path.c_str(), std::ios::out | std::ios::binary | std::ios::app);

  bool isUploading = file.is_open();

  if (!isUploading)
    std::cerr << "[FileUploader] Error: Failed to open file at path: " << path << std::endl;
  return isUploading;
}

void FileUploader::writeData(const char *data, size_t length)
{
  if (file.is_open() && length > 0)
    file.write(data, length);
}

void FileUploader::closeFile()
{
  if (file.is_open())
    file.close();
}

void FileUploader::deleteFile()
{
  if (file.is_open())
    file.close();

  if (!currentFilePath.empty())
  {
    std::remove(currentFilePath.c_str());
    currentFilePath.clear();
  }
}

const std::string &FileUploader::getCurrentFilePath() const
{
  return currentFilePath;
}

std::string FileUploader::extractExtension(const std::string &contentType)
{

  size_t slashPos = contentType.find("/"); // video/mp4

  if (slashPos != std::string::npos)
  {
    std::string ext = contentType.substr(slashPos + 1);

    size_t semiPos = ext.find(";"); // it  can be like this "video/mp4; charset=UTF-8"

    if (semiPos != std::string::npos)
      ext = ext.substr(0, semiPos);
    return "." + ext;
  }
  return ".txt";
}

std::string FileUploader::buildUniquePath(const std::string &dir, std::string fileName, const std::string &fileExtension)
{
  static int fileCounter = 0;
  
  if (fileName.empty())
    fileName = "_" + fileExtension;

  std::stringstream ss;

  ss << dir;

  ss << std::time(NULL) << "_" << ++fileCounter << "_" << fileName;
  return ss.str();
}
