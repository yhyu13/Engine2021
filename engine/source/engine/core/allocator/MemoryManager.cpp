#include "engine-precompiled-header.h"
#include "MemoryManager.h"

#if !defined(_WIN32)
#include <execinfo.h>
#endif
#include <mutex>
#include <map>

#ifndef ALIGN
#define ALIGN(x, a)         (((x) + ((a) - 1)) & ~((a) - 1))
#endif

void longmarch::MemoryManager::Init()
{
    // initialize block size lookup table
    size_t j = 0;
    for (size_t i = 0; i <= kMaxBlockSize; i++)
    {
        if (i > kBlockSizes[j]) ++j;
        s_pBlockSizeLookup[i] = j;
    }
    // Sanity check!
    if (j != kNumBlockSizes - 1)
    {
        throw std::runtime_error("Memory manger pool initialization has failed.");
    }
    // initialize the allocators
    for (size_t i = 0; i < kNumBlockSizes; i++)
    {
        s_pAllocators[i].Reset(kBlockSizes[i], kPageSize, kAlignment);
    }
}

void longmarch::MemoryManager::Shutdown()
{
    /* We found that shared pointers might call deleter in the very end of the exit
       even after Shutdown() while s_pAllocators and s_pBlockSizeLookup
       are already deleted. To avoid that error, simply leave these memory
       for the operating system to clean up.
       */
    //delete[] s_pAllocators;
    //delete[] s_pBlockSizeLookup;
}

// Replacement for malloc()
[[nodiscard]]
void* longmarch::MemoryManager::Allocate(const size_t size) noexcept
{
    // There might be cases where allocation happens before we call Init, so we do init here
    std::call_once(s_flag_init, MemoryManager::Init);

#if CUSTOM_ALLOCATOR
    if (size <= kMaxBlockSize)
    [[likely]]
    {
        const std::size_t pool = s_pBlockSizeLookup[size];
        s_poolAllocations[pool] += 1;
        const std::size_t live = s_poolAllocations[pool].load() - s_poolFrees[pool].load();
        std::size_t peak = s_poolPeakLive[pool].load();
        while (live > peak && !s_poolPeakLive[pool].compare_exchange_weak(peak, live)) {}
        return (s_pAllocators + s_pBlockSizeLookup[size])->Allocate();
    }
    else
    [[unlikely]]
    {
        return malloc(size);
    }
#else
	return malloc(size);
#endif // CUSTOM_ALLOCATOR
}

// Replacement for free()
void longmarch::MemoryManager::Free(void* p, const size_t size) noexcept
{
#if CUSTOM_ALLOCATOR
    if (size <= kMaxBlockSize)
    [[likely]]
    {
        /*
        Find the block size that was used to allocate pointer p by querying the block header.
        */
        const std::size_t pool = s_pBlockSizeLookup[size];
        s_poolFrees[pool] += 1;
        (s_pAllocators + s_pBlockSizeLookup[size])->Free(p);
    }
    else
    [[unlikely]]
    {
        free(p);
    }
#else
	free(p);
#endif // CUSTOM_ALLOCATOR
}

std::vector<longmarch::MemoryManager::PoolStat> longmarch::MemoryManager::GetPoolStats()
{
    std::vector<PoolStat> stats;
    stats.reserve(kNumBlockSizes);
    for (std::size_t i = 0; i < kNumBlockSizes; ++i)
    {
        PoolStat s;
        s.blockSize = kBlockSizes[i];
        s.allocations = s_poolAllocations[i].load();
        s.frees = s_poolFrees[i].load();
        s.live = s.allocations >= s.frees ? s.allocations - s.frees : 0;
        s.peakLive = s_poolPeakLive[i].load();
        stats.push_back(s);
    }
    return stats;
}

namespace
{
	struct TrackedSite
	{
		std::vector<void*> frames;
		std::size_t allocations{ 0 };
		std::size_t bytes{ 0 };
	};
	std::mutex g_siteMutex;
	std::map<std::vector<void*>, TrackedSite> g_sites;
}

void longmarch::MemoryManager::EnableSiteTracking(bool enabled)
{
	std::lock_guard<std::mutex> lock(g_siteMutex);
	s_trackSites.store(enabled);
	if (enabled) g_sites.clear();
}

bool longmarch::MemoryManager::SiteTrackingEnabled()
{
	return s_trackSites.load();
}

void longmarch::MemoryManager::RecordAllocationSite(std::size_t size)
{
#if !defined(_WIN32)
	void* frames[8] = {};
	const int count = ::backtrace(frames, 8);
	std::vector<void*> key(frames + 2, frames + (count > 2 ? count : 2));
	std::lock_guard<std::mutex> lock(g_siteMutex);
	auto& site = g_sites[key];
	if (site.frames.empty()) site.frames = key;
	site.allocations += 1;
	site.bytes += size;
#else
	(void)size;
#endif
}

std::vector<longmarch::MemoryManager::SiteInfo> longmarch::MemoryManager::GetAllocationSites()
{
	std::lock_guard<std::mutex> lock(g_siteMutex);
	std::vector<SiteInfo> out;
	out.reserve(g_sites.size());
	for (const auto& [key, site] : g_sites)
	{
		SiteInfo info;
		info.frames = site.frames;
		info.allocations = site.allocations;
		info.bytes = site.bytes;
		out.push_back(info);
	}
	std::sort(out.begin(), out.end(), [](const SiteInfo& a, const SiteInfo& b) { return a.bytes > b.bytes; });
	return out;
}
