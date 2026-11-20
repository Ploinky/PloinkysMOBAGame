#pragma once
#ifndef ASSET_MOUNT_H
#define ASSET_MOUNT_H

#include <vector>
#include <string>
#include <cstdint>

namespace paklib {
    class PakFile;
}

class IAssetMount {
public:
    virtual ~IAssetMount() = default;
    virtual std::vector<uint8_t> LoadFile(std::string fileName) = 0;
    virtual std::vector<std::string> GetFileNamesByExtension(
        const std::string strPathToSearch,
        const std::string strFileEnding
    ) = 0;
};

class CAssetMountFileSystem : public IAssetMount {
public:
    CAssetMountFileSystem(std::string strPathRoot);
    virtual std::vector<uint8_t> LoadFile(std::string fileName) override;
    virtual std::vector<std::string> GetFileNamesByExtension(
        const std::string strPathToSearch,
        const std::string strFileEnding
    ) override;

private:
    std::string m_strPathRoot;
};

class CAssetMountPak : public IAssetMount {
public:
    ~CAssetMountPak();
    CAssetMountPak(paklib::PakFile* file);
    virtual std::vector<uint8_t> LoadFile(std::string fileName) override;
    virtual std::vector<std::string> GetFileNamesByExtension(
        const std::string strPathToSearch,
        const std::string strFileEnding
    ) override;

private:
	paklib::PakFile* m_file;
};

#endif