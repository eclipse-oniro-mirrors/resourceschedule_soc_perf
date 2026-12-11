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

#include "socperfconfig_fuzzer.h"
#include "socperf_fuzz_mock.h"
#include "socperf_config.h"
#include "socperf_common.h"

#include <memory>

namespace OHOS {
namespace SOCPERF {
namespace {
    constexpr size_t MIN_DATA_SIZE = sizeof(int32_t) + sizeof(uint8_t);
    constexpr int32_t BOUNDARY_ZERO = 0;
    constexpr int32_t BOUNDARY_NEGATIVE_ONE = -1;
    constexpr int32_t BOUNDARY_ONE = 1;
    constexpr int32_t BOUNDARY_TWO = 2;
    constexpr int32_t FUZZ_SUCCESS = 0;
    constexpr size_t DATA_INDEX_ONE = 1;

    enum TestCaseIndex {
        TEST_BASIC_OPERATIONS = 0,
        TEST_GOV_RES_ID_BOUNDARY,
        TEST_VALID_RES_ID_BOUNDARY,
        TEST_RESOURCE_NODE_ACCESS,
        TEST_UTILITY_FUNCTIONS,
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

    void BuildConfigFixture(SocPerfConfig& config)
    {
        static bool isFixtureBuilt = false;
        if (isFixtureBuilt) {
            return;
        }
        auto govNode = std::make_shared<GovResNode>(MIN_RESOURCE_ID, "fuzz_gov_node", WRITE_NODE);
        govNode->def = BOUNDARY_ZERO;
        config.resourceNodeInfo_[MIN_RESOURCE_ID] = govNode;
        auto normalId = MIN_RESOURCE_ID + RES_ID_NUMS_PER_TYPE;
        auto normalNode = std::make_shared<ResourceNode>(normalId, "fuzz_normal_node", WRITE_NODE, false, false);
        normalNode->def = BOUNDARY_ZERO;
        config.resourceNodeInfo_[normalId] = normalNode;
        config.sceneResourceInfo_["fuzz_scene"] = std::make_shared<SceneResNode>("fuzz_scene", WRITE_NODE);
        isFixtureBuilt = true;
    }

    void TestIsGovResIdBoundary(SocPerfConfig& config)
    {
        int32_t boundaryIds[] = {
            MIN_RESOURCE_ID, MAX_RESOURCE_ID,
            MIN_RESOURCE_ID - BOUNDARY_ONE, MAX_RESOURCE_ID + BOUNDARY_ONE,
            BOUNDARY_ZERO, BOUNDARY_NEGATIVE_ONE,
            MIN_RESOURCE_ID + RES_ID_NUMS_PER_TYPE,
            MIN_RESOURCE_ID + RES_ID_NUMS_PER_TYPE * BOUNDARY_TWO
        };
        for (int32_t id : boundaryIds) {
            (void)config.IsGovResId(id);
        }
    }

    void TestIsValidResIdBoundary(SocPerfConfig& config)
    {
        int32_t boundaryIds[] = {
            MIN_RESOURCE_ID, MAX_RESOURCE_ID,
            MIN_RESOURCE_ID - BOUNDARY_ONE, MAX_RESOURCE_ID + BOUNDARY_ONE,
            BOUNDARY_ZERO, BOUNDARY_NEGATIVE_ONE,
            (MIN_RESOURCE_ID + MAX_RESOURCE_ID) / BOUNDARY_TWO
        };
        for (int32_t id : boundaryIds) {
            (void)config.IsValidResId(id);
        }
    }

    void TestResourceNodeAccess(SocPerfConfig& config, int32_t resId)
    {
        auto it = config.resourceNodeInfo_.find(resId);
        if (it != config.resourceNodeInfo_.end() && it->second != nullptr) {
            (void)it->second->id;
            (void)it->second->name;
            (void)it->second->def;
            (void)it->second->persistMode;
            (void)it->second->isGov;
            (void)it->second->isMaxValue;
            (void)it->second->trace;
        }
    }

    void TestConfigMembersAccess(SocPerfConfig& config)
    {
        (void)config.minThermalLvl_;
        (void)(config.reportFunc_ != nullptr);
        (void)(config.scenarioFunc_ != nullptr);
        (void)config.resourceNodeInfo_.size();
        (void)config.sceneResourceInfo_.size();
        (void)config.configPerfActionsInfo_.size();
        (void)config.interAction_.size();
    }

    void TestUtilityFunctions(int32_t resId)
    {
        (void)IsValidRangeResId(resId);
        (void)IsValidRangeResId(MIN_RESOURCE_ID);
        (void)IsValidRangeResId(MAX_RESOURCE_ID);
        (void)IsValidRangeResId(BOUNDARY_ZERO);
        (void)IsValidRangeResId(BOUNDARY_NEGATIVE_ONE);

        (void)IsValidPersistMode(WRITE_NODE);
        (void)IsValidPersistMode(REPORT_TO_PERFSO);
        (void)IsValidPersistMode(BOUNDARY_NEGATIVE_ONE);
    }

    void TestBasicOperations(SocPerfConfig& config, int32_t resId)
    {
        (void)config.IsGovResId(resId);
        (void)config.IsValidResId(resId);
        TestResourceNodeAccess(config, resId);
        TestConfigMembersAccess(config);
        TestUtilityFunctions(resId);
    }

    bool RunFuzzTest(const uint8_t* data, size_t size)
    {
        if (data == nullptr || size < MIN_DATA_SIZE) {
            return false;
        }

        SocPerfConfig& config = SocPerfConfig::GetInstance();
        BuildConfigFixture(config);
        int32_t resId = ReadInt32(data);
        uint8_t testCase = data[size - DATA_INDEX_ONE] % TEST_CASE_COUNT;

        switch (testCase) {
            case TEST_BASIC_OPERATIONS:
                TestBasicOperations(config, resId);
                break;
            case TEST_GOV_RES_ID_BOUNDARY:
                TestIsGovResIdBoundary(config);
                break;
            case TEST_VALID_RES_ID_BOUNDARY:
                TestIsValidResIdBoundary(config);
                break;
            case TEST_RESOURCE_NODE_ACCESS:
                TestResourceNodeAccess(config, resId);
                TestConfigMembersAccess(config);
                break;
            case TEST_UTILITY_FUNCTIONS:
            default:
                TestUtilityFunctions(resId);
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

