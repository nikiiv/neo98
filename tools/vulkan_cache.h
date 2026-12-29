// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include <vulkan/vulkan.h>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <unistd.h>
#include <vector>

// A disposable driver blob in host-private storage. Never accept files from
// a guest, imported machine or snapshot. The checksum detects damaged files.
namespace HostVulkan::CacheFile
{
using Bytes = std::vector<unsigned char>;
constexpr size_t MaxSize = 16 * 1024 * 1024;
struct Header
{
    uint32_t version, driver, size, checksum;
};
constexpr uint32_t Version = 1;

inline uint32_t Checksum(const Bytes &bytes)
{
    uint32_t result = 2166136261u;
    for (auto byte : bytes) result = (result ^ byte) * 16777619u;
    return result;
}

inline bool Compatible(const Bytes &bytes, const VkPhysicalDeviceProperties &gpu)
{
    // Compare serialized bytes without ever loading an invalid enum from disk.
    VkPipelineCacheHeaderVersionOne expected{sizeof expected, VK_PIPELINE_CACHE_HEADER_VERSION_ONE,
                                              gpu.vendorID, gpu.deviceID, {}};
    static_assert(sizeof expected == 4 * sizeof(uint32_t) + VK_UUID_SIZE);
    std::memcpy(expected.pipelineCacheUUID, gpu.pipelineCacheUUID, VK_UUID_SIZE);
    return bytes.size() > sizeof expected && bytes.size() <= MaxSize &&
           !std::memcmp(bytes.data(), &expected, sizeof expected);
}

inline Bytes Load(const std::string &path, const VkPhysicalDeviceProperties &gpu)
{
    Bytes bytes;
    if (path.empty()) return bytes;
    auto file = std::fopen(path.c_str(), "rb");
    if (!file) return bytes;
    Header header{};
    if (std::fread(&header, sizeof header, 1, file) == 1 && header.version == Version &&
        header.driver == gpu.driverVersion && header.size <= MaxSize && header.size)
    {
        bytes.resize(header.size);
        if (std::fread(bytes.data(), 1, bytes.size(), file) != bytes.size() ||
            std::fgetc(file) != EOF || std::ferror(file) || !Compatible(bytes, gpu) ||
            Checksum(bytes) != header.checksum)
            bytes.clear();
    }
    std::fclose(file);
    return bytes;
}

inline bool Save(const std::string &path, const VkPhysicalDeviceProperties &gpu, const Bytes &bytes)
{
    if (path.empty() || !Compatible(bytes, gpu)) return false;
    const Header header{Version, gpu.driverVersion, uint32_t(bytes.size()), Checksum(bytes)};
    std::string temp = path + ".XXXXXX";
    int fd = mkstemp(temp.data());
    if (fd < 0) return false;
    bool ok = false;
    if (auto file = fdopen(fd, "wb"))
    {
        ok = std::fwrite(&header, sizeof header, 1, file) == 1 &&
             std::fwrite(bytes.data(), 1, bytes.size(), file) == bytes.size();
        if (std::fclose(file)) ok = false;
    }
    else close(fd);
    if (ok && !std::rename(temp.c_str(), path.c_str())) return true;
    std::remove(temp.c_str());
    return false;
}
}
