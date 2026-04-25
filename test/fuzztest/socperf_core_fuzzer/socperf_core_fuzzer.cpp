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
    constexpr size_t MIN_DATA_SIZE = sizeof(int32_t);
    constexpr size_t DATA_INDEX_ZERO = 0;
    constexpr int32_t FUZZ_SUCCESS = 0;
    constexpr int32_t BOUNDARY_ONE = 1;
    constexpr int32_t BOUNDARY_NEGATIVE_ONE = -1;
    constexpr size_t BOUNDARY_CMD_COUNT = 6;

    enum TestCaseIndex {
        TEST_INIT_AND_BASIC = 0,
        TEST_PERF_REQUEST,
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

    void TestInitAndBasic(SocPerf& socperf)
    {
        (void)socperf.Init();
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
        socperf.RequestDeviceMode("test_mode", true);
        socperf.RequestDeviceMode("test_mode", false);
        socperf.RequestDeviceMode("", true);
        socperf.RequestDeviceMode("invalid_mode", false);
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
            BOUNDARY_NEGATIVE_ONE, MAX_INT32_VALUE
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

        SocPerf socperf;
        (void)socperf.Init();

        int32_t cmdId = *reinterpret_cast<const int32_t*>(data);
        std::string msg = "fuzz_test";
        uint8_t testCase = data[DATA_INDEX_ZERO] % TEST_CASE_COUNT;

        switch (testCase) {
            case TEST_INIT_AND_BASIC:
                TestInitAndBasic(socperf);
                break;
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

