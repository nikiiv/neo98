// SPDX-License-Identifier: GPL-2.0-or-later
// Host test. Only the Vulkan headers are required.
#include "../../tools/vulkan_cache.h"
#include <cassert>
#include <fstream>

int main()
{
    using namespace HostVulkan::CacheFile;
    char directory[] = "cache-test-XXXXXX";
    assert(mkdtemp(directory));
    std::string file = std::string(directory) + "/driver.bin";
    VkPhysicalDeviceProperties gpu{};
    gpu.vendorID = 1;
    gpu.deviceID = 2;
    gpu.driverVersion = 3;
    gpu.pipelineCacheUUID[0] = 4;
    VkPipelineCacheHeaderVersionOne header{sizeof header, VK_PIPELINE_CACHE_HEADER_VERSION_ONE,
                                            gpu.vendorID, gpu.deviceID, {4}};
    Bytes bytes(sizeof header + 16, 42);
    std::memcpy(bytes.data(), &header, sizeof header);
    assert(Load(file, gpu).empty());
    assert(!Save("", gpu, bytes) && !Save(file + "/missing", gpu, bytes));
    assert(Save(file, gpu, bytes));
    assert(Load(file, gpu) == bytes);
    for (int i = 0; i < 4; ++i)
    {
        auto other = gpu;
        if (i == 0) ++other.driverVersion;
        if (i == 1) ++other.deviceID;
        if (i == 2) ++other.vendorID;
        if (i == 3) ++other.pipelineCacheUUID[15];
        assert(Load(file, other).empty());
    }
    Bytes wrong = bytes;
    wrong[0] ^= 1;
    assert(!Save(file, gpu, wrong));
    wrong = bytes;
    wrong[7] = 255; // Outside the Vulkan enum's representable range.
    assert(!Save(file, gpu, wrong));
    wrong = bytes;
    wrong[4] ^= 1;
    assert(!Save(file, gpu, wrong));
    assert(!Save(file, gpu, Bytes(sizeof header)));
    assert(Load(file, gpu) == bytes);
    bytes.back() = 55;
    assert(Save(file, gpu, bytes) && Load(file, gpu) == bytes);
    auto damaged = [&](Header h, size_t count) {
        std::ofstream out(file, std::ios::binary);
        out.write(reinterpret_cast<const char *>(&h), sizeof h);
        out.write(reinterpret_cast<const char *>(bytes.data()), count);
        out.close();
        assert(out && Load(file, gpu).empty());
    };
    Header h{Version, gpu.driverVersion, uint32_t(bytes.size()), Checksum(bytes)};
    damaged(h, bytes.size() - 1);
    bytes.push_back(1);
    damaged(h, bytes.size());
    bytes.pop_back();
    bytes.back() ^= 1;
    damaged(h, bytes.size());
    h.checksum = Checksum(bytes);
    ++h.version;
    damaged(h, bytes.size());
    h.version = Version;
    h.size = MaxSize + 1;
    damaged(h, 0);
    assert(!unlink(file.c_str()));
    assert(!rmdir(directory));
}
