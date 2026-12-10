/*
 * Copyright (c) 2024-2024 Huawei Device Co., Ltd.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include "socperf_core_fuzzer.h"
#include "socperf_fuzz_mock.h"
#include "socperf.h"
#include "socperf_common.h"

namespace OHOS {
namespace SOCPERF {
namespace {
    constexpr size_t MIN_DATA_SIZE = sizeof(int32_t) + sizeof(uint8_t);
    constexpr size_t DATA_INDEX_ONE = 1;
    constexpr int32_t FUZZ_SUCCESS = 0;
    constexpr int32_t BOUNDARY_ONE = 1;
    constexpr int32_t BOUNDARY_NEGATIVE_ONE = -1;
    constexpr size_t BOUNDARY_CMD_COUNT = 6;
    constexpr int32_t MAX_SAFE_CMD_ID = MAX_INT32_VALUE - 100000;

    enum TestCaseIndex {
        TEST_PERF_REQUEST = 0,
        TEST_PERF_REQUEST_EX,
        TEST_LIMIT_REQUEST,
        TEST_POWER_THERMAL_BOOST,
        TEST_DEVICE_MODE,
        TEST_THERMAL_LEVEL,
        TEST_STATUS_AND_COUNT,
        TEST_BOUNDARY_CMD_IDS,
        TEST_CASE_COUNT
    };
}

    static int32_t ReadInt32(const uint8_t* data)
    {
        uint32_t raw = static_cast<uint32_t>(data[0]) |
            (static_cast<uint32_t>(data[1]) << 8) |
            (static_cast<uint32_t>(data[2]) << 16) |
            (static_cast<uint32_t>(data[3]) << 24);
        return static_cast<int32_t>(raw);
    }

    SocPerf& GetSocPerf()
    {
        static SocPerf socperf;
        static bool isInit = socperf.Init();
        (void)isInit;
        return socperf;
    }

    void TestPerfRequest(SocPerf& socperf, int32_t cmdId, const std::string& msg)
    {
        socperf.PerfRequest(cmdId, msg);
        socperf.PerfRequest(MIN_RESOURCE_ID, msg);
        socperf.PerfRequest(MAX_RESOURCE_ID, msg);
        socperf.PerfRequest(BOUNDARY_NEGATIVE_ONE, msg);
    }

    void TestPerfRequestEx(SocPerf& socperf, int32_t cmdId, const std::string& msg)
    {
        socperf.PerfRequestEx(cmdId, true, msg);
        socperf.PerfRequestEx(cmdId, false, msg);
        socperf.PerfRequestEx(MIN_RESOURCE_ID, true, msg);
        socperf.PerfRequestEx(MAX_RESOURCE_ID, false, msg);
        socperf.PerfRequestEx(BOUNDARY_NEGATIVE_ONE, true, msg);
    }

    void TestLimitRequest(SocPerf& socperf, int32_t clientId, const std::string& msg)
    {
        std::vector<int32_t> tags = {MIN_RESOURCE_ID, MAX_RESOURCE_ID};
        std::vector<int64_t> configs = {MAX_INT_VALUE, MIN_INT_VALUE};
        socperf.LimitRequest(clientId, tags, configs, msg);

        std::vector<int32_t> emptyTags;
        std::vector<int64_t> emptyConfigs;
        socperf.LimitRequest(clientId, emptyTags, emptyConfigs, msg);

        std::vector<int32_t> singleTag = {MIN_RESOURCE_ID};
        std::vector<int64_t> singleConfig = {INVALID_VALUE};
        socperf.LimitRequest(BOUNDARY_NEGATIVE_ONE, singleTag, singleConfig, msg);
    }

    void TestPowerThermalBoost(SocPerf& socperf, const std::string& msg)
    {
        socperf.PowerLimitBoost(true, msg);
        socperf.PowerLimitBoost(false, msg);
        socperf.PowerLimitBoost(true, msg);

        socperf.ThermalLimitBoost(true, msg);
        socperf.ThermalLimitBoost(false, msg);
        socperf.ThermalLimitBoost(true, msg);
    }

    void TestDeviceMode(SocPerf& socperf)
    {
        socperf.RequestDeviceMode("actionmode:weakaction", true);
        socperf.RequestDeviceMode("actionmode:weakaction", false);
        socperf.RequestDeviceMode("powerStatus:perfMode", true);
        socperf.RequestDeviceMode("powerStatus:perfMode", false);
        socperf.RequestDeviceMode("test_mode", true);
        socperf.RequestDeviceMode("", false);
    }

    void TestThermalLevel(SocPerf& socperf, int32_t level)
    {
        socperf.SetThermalLevel(level);
        socperf.SetThermalLevel(DEFAULT_THERMAL_LVL);
        socperf.SetThermalLevel(BOUNDARY_NEGATIVE_ONE);
        socperf.SetThermalLevel(MAX_INT32_VALUE);
    }

    void TestStatusAndCount(SocPerf& socperf, const std::string& msg)
    {
        socperf.SetRequestStatus(true, msg);
        socperf.SetRequestStatus(false, msg);
        socperf.SetRequestStatus(true, msg);

        (void)socperf.RequestCmdIdCount(msg);
        (void)socperf.RequestCmdIdCount("");
    }

    void TestBoundaryCmdIds(SocPerf& socperf, const std::string& msg)
    {
        int32_t boundaryCmds[BOUNDARY_CMD_COUNT] = {
            MIN_RESOURCE_ID, MAX_RESOURCE_ID,
            MIN_RESOURCE_ID - BOUNDARY_ONE, MAX_RESOURCE_ID + BOUNDARY_ONE,
            BOUNDARY_NEGATIVE_ONE, MAX_SAFE_CMD_ID
        };
        for (size_t i = 0; i < BOUNDARY_CMD_COUNT; ++i) {
            socperf.PerfRequest(boundaryCmds[i], msg);
            socperf.PerfRequestEx(boundaryCmds[i], true, msg);
            socperf.PerfRequestEx(boundaryCmds[i], false, msg);
        }
    }

    bool RunFuzzTest(const uint8_t* data, size_t size)
    {
        if (data == nullptr || size < MIN_DATA_SIZE) {
            return false;
        }

        SocPerf& socperf = GetSocPerf();

        int32_t cmdId = ReadInt32(data);
        std::string msg = "fuzz_test";
        uint8_t testCase = data[size - DATA_INDEX_ONE] % TEST_CASE_COUNT;

        switch (testCase) {
            case TEST_PERF_REQUEST:
                TestPerfRequest(socperf, cmdId, msg);
                break;
            case TEST_PERF_REQUEST_EX:
                TestPerfRequestEx(socperf, cmdId, msg);
                break;
            case TEST_LIMIT_REQUEST:
                TestLimitRequest(socperf, cmdId, msg);
                break;
            case TEST_POWER_THERMAL_BOOST:
                TestPowerThermalBoost(socperf, msg);
                break;
            case TEST_DEVICE_MODE:
                TestDeviceMode(socperf);
                break;
            case TEST_THERMAL_LEVEL:
                TestThermalLevel(socperf, cmdId);
                break;
            case TEST_STATUS_AND_COUNT:
                TestStatusAndCount(socperf, msg);
                break;
            case TEST_BOUNDARY_CMD_IDS:
            default:
                TestBoundaryCmdIds(socperf, msg);
                break;
        }
        return true;
    }
} // namespace SOCPERF
} // namespace OHOS

/* Fuzzer entry point */
extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    OHOS::SOCPERF::MockProcess();
    OHOS::SOCPERF::RunFuzzTest(data, size);
    return OHOS::SOCPERF::FUZZ_SUCCESS;
}

