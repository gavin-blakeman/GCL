//*********************************************************************************************************************************
//
// PROJECT:							General Class Library (GCL)
// FILE:								Resource Utilisations (CPU and Memory)
// SUBSYSTEM:						General Class Library Exception subsystem
// LANGUAGE:						C++
// TARGET OS:						All (Standard C++)
// NAMESPACE:						GCL
// AUTHOR:							Gavin Blakeman.
// LICENSE:             GPLv2
//
//                      Copyright 2015-2022, 2024 Gavin Blakeman.
//                      This file is part of the General Class Library (GCL)
//
//                      GCL is free software: you can redistribute it and/or modify it under the terms of the GNU General
//                      Public License as published by the Free Software Foundation, either version 2 of the License, or
//                      (at your option) any later version.
//
//                      GCL is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the
//                      implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License
//                      for more details.
//
//                      You should have received a copy of the GNU General Public License along with GCL.  If not,
//                      see <http://www.gnu.org/licenses/>.
//
// OVERVIEW:            A class for determining resource utilisations.
//
// CLASSES INCLUDED:    CResourceUsage
//
// FUNCTIONS INCLUDED:  None
//
// HISTORY:             2026-12-23 GGB - Windows: builds (PDH wide-string calls, the swap members); macOS: sysctl() and the
//                                       used RAM; getHostName() on Windows (GetComputerNameA) and macOS.
//                      2026-12-23 GGB - /proc/stat read checked (fopen, fscanf) and read with %llu.
//                      2015-09-22 GGB - AIRDAS 2015.09 release
//                      2015-01-02/GGB - File created.
//
//*********************************************************************************************************************************

#include "include/resource.h"

#include <cstdlib>
#include <cstdio>

#if defined(_WIN32)

#include "windows.h"
#include <tchar.h>
#include <pdh.h>

#elif defined(__linux__)

#include "sys/types.h"
#include "sys/sysinfo.h"
#include "unistd.h"
#include "limits.h"

#elif defined(__MACH__)

#include "sys/types.h"
#include "sys/sysctl.h"
#include "mach/vm_statistics.h"
#include <mach/mach_types.h>
#include <mach/mach_init.h>
#include <mach/mach_host.h>
#include <mach/mach.h>
#include <unistd.h>

#else
#endif

namespace GCL
{
#if defined(__linux__)
  namespace
  {
    /// @brief    Reads the totals of the "cpu" line of /proc/stat.
    /// @returns  false if the file could not be opened or the line read.

    bool readCpuTotals(unsigned long long &user, unsigned long long &userLow, unsigned long long &sys,
                       unsigned long long &idle)
    {
      FILE *file = std::fopen("/proc/stat", "r");

      if (file == nullptr)
      {
        return false;
      }

      bool const read = (std::fscanf(file, "cpu %llu %llu %llu %llu", &user, &userLow, &sys, &idle) == 4);

      std::fclose(file);
      return read;
    }
  }
#endif

  /// @brief Constructor. Must initialise certain values.
  /// @throws None.
  /// @version 2015-01-02/GGB - Function created.

  CResourceUsage::CResourceUsage()
  {
#if defined(_WIN32)

    PdhOpenQueryW(nullptr, 0, &cpuQuery);
    PdhAddCounterW(cpuQuery, L"\\Processor(_Total)\\% Processor Time", 0, &cpuTotal);
    PdhCollectQueryData(cpuQuery);

#elif defined(__linux__)

    if (!readCpuTotals(lastTotalUser, lastTotalUserLow, lastTotalSys, lastTotalIdle))
    {
      lastTotalUser = lastTotalUserLow = lastTotalSys = lastTotalIdle = 0;
    }

#elif defined(__MACH__)
#else

#endif
  }

  /// @brief Determine the CPU usage.
  /// @throws None.
  /// @version 2015-01-02/GGB - Function created.

  void CResourceUsage::determineCPU()
  {
#if defined(_WIN32)
    PDH_FMT_COUNTERVALUE counterVal;

    PdhCollectQueryData(cpuQuery);
    PdhGetFormattedCounterValue(cpuTotal, PDH_FMT_DOUBLE, nullptr, &counterVal);

    percentCPU_ = counterVal.doubleValue;
#elif defined (__linux__)
    system_t totalUser;
    system_t totalUserLow;
    system_t totalSys;
    system_t totalIdle;
    system_t total;

    if (!readCpuTotals(totalUser, totalUserLow, totalSys, totalIdle))
    {
      percentCPU_ = -1.0;
      return;
    }

    if (totalUser < lastTotalUser || totalUserLow < lastTotalUserLow || totalSys < lastTotalSys || totalIdle < lastTotalIdle)
    {
      //Overflow detection. Just skip this value.

      percentCPU_ = -1.0;
     }
    else
    {
      total = (totalUser - lastTotalUser) + (totalUserLow - lastTotalUserLow) + (totalSys - lastTotalSys);
      percentCPU_ = static_cast<double>(total);
      total += (totalIdle - lastTotalIdle);
      percentCPU_ = (total == 0) ? 0.0 : percentCPU_ / static_cast<double>(total) * 100;   // no ticks since the last call
    };

    lastTotalUser = totalUser;
    lastTotalUserLow = totalUserLow;
    lastTotalSys = totalSys;
    lastTotalIdle = totalIdle;

#elif defined(__MACH__)
#else
    percentCPU_ = 0;
#endif
  }

  /// @brief Determine the memory usage.
  /// @throws None.
  /// @version 2015-01-02/GGB - Function created.

  void CResourceUsage::determineMemory()
  {
#if defined(_WIN32)

    MEMORYSTATUSEX memInfo;

    memInfo.dwLength = sizeof(MEMORYSTATUSEX);
    GlobalMemoryStatusEx(&memInfo);

    totalRAM_ = memInfo.ullTotalPhys;
    usedRAM_ = memInfo.ullTotalPhys - memInfo.ullAvailPhys;

    totalSwap_ = memInfo.ullTotalPageFile - totalRAM_;
    usedSwap_ = memInfo.ullTotalPageFile - memInfo.ullAvailPageFile - usedRAM_;

#elif defined (__linux__)

    struct sysinfo memInfo;

    sysinfo(&memInfo);

    totalRAM_ = memInfo.totalram;
    totalRAM_ *= memInfo.mem_unit;

    usedRAM_ = memInfo.totalram - memInfo.freeram;
    usedRAM_ *= memInfo.mem_unit;

    totalSwap_ = memInfo.totalswap;
    totalSwap_ *= memInfo.mem_unit;

    usedSwap_ = memInfo.totalswap - memInfo.freeswap;
    usedSwap_ *= memInfo.mem_unit;

#elif defined(__MACH__)

    int mib[2] = {CTL_HW, HW_MEMSIZE};
    int64_t physical_memory = 0;
    size_t length = sizeof(physical_memory);
    sysctl(mib, 2, &physical_memory, &length, nullptr, 0);
    totalRAM_ = static_cast<size_t>(physical_memory);

    vm_size_t page_size;
    mach_port_t mach_port;
    mach_msg_type_number_t count;
    vm_statistics64_data_t vm_stats;

    mach_port = mach_host_self();
    count = sizeof(vm_stats) / sizeof(natural_t);
    if (KERN_SUCCESS == host_page_size(mach_port, &page_size) && KERN_SUCCESS == host_statistics64(mach_port, HOST_VM_INFO,
                                            (host_info64_t)&vm_stats, &count))
    {
      usedRAM_ = static_cast<size_t>((static_cast<int64_t>(vm_stats.active_count) + static_cast<int64_t>(vm_stats.inactive_count) +
                                      static_cast<int64_t>(vm_stats.wire_count)) * static_cast<int64_t>(page_size));
    }

#else

#endif

  }

  /// @brief      Gets the host name of the system the software is running on.

  std::string getHostName()
  {
#if defined(_WIN32)
    char hostname[MAX_COMPUTERNAME_LENGTH + 1] = {};
    DWORD size = sizeof(hostname);
    return GetComputerNameA(hostname, &size) ? std::string(hostname, size) : std::string();
#else
    char hostname[256] = {};       // POSIX: at most 255 bytes (HOST_NAME_MAX is not defined on macOS)
    return (gethostname(hostname, sizeof(hostname) - 1) == 0) ? std::string(hostname) : std::string();
#endif
  }
}
