#include <common/AssetMount.h>

#include <fstream>
#include <filesystem>

#include <common/logger.h>
#include <paklib/pak-file.h>
#include <regex>

// straight from filesystem
CAssetMountFileSystem::CAssetMountFileSystem(std::string strPathRoot) {
    this->m_strPathRoot = strPathRoot;
}

std::vector<uint8_t> CAssetMountFileSystem::LoadFile(std::string fileName) {
	std::ifstream inputFile(m_strPathRoot + "/" + fileName, std::ios_base::binary);

    inputFile.seekg(0, std::ios_base::end);
    auto length = inputFile.tellg();
    inputFile.seekg(0, std::ios_base::beg);

    if(length == -1) {
        return {};
    }

    // Make a buffer of the exact size of the file and read the data into it.
    std::vector<uint8_t> buffer(length);
    inputFile.read(reinterpret_cast<char*>(buffer.data()), length);

    inputFile.close();
    return buffer;
}

std::vector<std::string> CAssetMountFileSystem::GetFileNamesByExtension(
    const std::string strPathToSearch,
    const std::string strFileEnding
) {
    std::vector<std::string> vecFileNames;

    Logger::FormatMsg("Searching %s for content", strPathToSearch.c_str());

    if (!std::filesystem::exists(m_strPathRoot + "/" + strPathToSearch)) {
        return vecFileNames;
    }

    for(std::filesystem::directory_entry entry : std::filesystem::recursive_directory_iterator(m_strPathRoot + "/" + strPathToSearch)) {
        Logger::FormatMsg("\tFound inside %s: %s", strPathToSearch.c_str(), entry.path().string().c_str());
        if(entry.is_regular_file() && !entry.path().extension().string().compare(strFileEnding)) {
            Logger::FormatMsg("\t\t%s is a file", entry.path().string().c_str());
            std::string strPathToPush = std::regex_replace(entry.path().lexically_relative(m_strPathRoot).string(), std::regex("\\\\"), "/");
            Logger::FormatMsg("\tpushing %s", strPathToPush.c_str());
            vecFileNames.push_back(strPathToPush);
        }
    }

    return vecFileNames;
}

// from pak files
CAssetMountPak::CAssetMountPak(paklib::PakFile* file) {
    this->m_file = file;
}

CAssetMountPak::~CAssetMountPak() {
    delete this->m_file;
}

std::vector<uint8_t> CAssetMountPak::LoadFile(std::string fileName) {
	// check if any of our paks have the file
    if (m_file->HasFile(fileName)) {
        return m_file->GetFileData(fileName);
    }

	return {};
}

std::vector<std::string> CAssetMountPak::GetFileNamesByExtension(
    const std::string strPathToSearch,
    const std::string strFileEnding
) {
    std::vector<std::string> vecFileNames;

    Logger::FormatMsg("Searching %s for content", strPathToSearch.c_str());

    for (const paklib::PakFileTableEntry& entry : m_file->entries) {
        if (entry.FilePath.starts_with(strPathToSearch + "/") && entry.FilePath.ends_with(strFileEnding)) {
            vecFileNames.push_back(entry.FilePath);
        }
    }

    return vecFileNames;
}