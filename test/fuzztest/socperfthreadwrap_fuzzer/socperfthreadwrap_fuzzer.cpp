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

#include "socperfthreadwrap_fuzzer.h"
#include "socperf_fuzz_mock.h"
#include "socperf_thread_wrap.h"
#include "socperf_common.h"

namespace OHOS {
namespace SOCPERF {
namespace {
    constexpr size_t MIN_DATA_SIZE = sizeof(int32_t);
    constexpr size_t RESACTION_DATA_SIZE = sizeof(int32_t) + sizeof(int64_t);
    constexpr int32_t TWO = 2;
    constexpr int32_t DEFAULT_DURATION = 0;
    constexpr int32_t DEFAULT_CMD_ID = 0;
    constexpr int64_t DEFAULT_END_TIME = 0;
    constexpr int32_t BOUNDARY_ONE = 1;
    constexpr int32_t BOUNDARY_NEGATIVE_ONE = -1;
    constexpr int32_t FUZZ_SUCCESS = 0;
    constexpr size_t DATA_INDEX_ZERO = 0;

    enum TestCaseIndex {
        TEST_BASIC_OPERATIONS = 0,
        TEST_BOUNDARY_RES_IDS,
        TEST_BOUNDARY_VALUES,
        TEST_ACTION_TYPES,
        TEST_STATE_TRANSITIONS,
        TEST_CASE_COUNT
    };
}

    std::shared_ptr<ResAction> CreateResAction(int64_t value, int32_t type)
    {
        return std::make_shared<ResAction>(
            value, DEFAULT_DURATION, type, EVENT_ON, DEFAULT_CMD_ID, DEFAULT_END_TIME);
    }

    void TestBoundaryResIds(SocPerfThreadWrap& wrap)
    {
        int32_t boundaryIds[] = {
            MIN_RESOURCE_ID, MAX_RESOURCE_ID,
            MIN_RESOURCE_ID - BOUNDARY_ONE, MAX_RESOURCE_ID + BOUNDARY_ONE,
            DEFAULT_CMD_ID, BOUNDARY_NEGATIVE_ONE
        };
        for (int32_t resId : boundaryIds) {
            auto item = std::make_shared<ResActionItem>(resId);
            item->resAction = CreateResAction(resId, ACTION_TYPE_PERF);
            wrap.DoFreqActionPack(item);
        }
    }

    void TestBoundaryValues(SocPerfThreadWrap& wrap)
    {
        int64_t boundaryValues[] = {
            DEFAULT_END_TIME, MAX_INT_VALUE, MIN_INT_VALUE, INVALID_VALUE
        };
        for (int64_t value : boundaryValues) {
            auto item = std::make_shared<ResActionItem>(MIN_RESOURCE_ID);
            item->resAction = CreateResAction(value, ACTION_TYPE_PERF);
            wrap.DoFreqActionPack(item);
        }
    }

    void TestActionTypes(SocPerfThreadWrap& wrap)
    {
        for (int32_t type = ACTION_TYPE_PERF; type < ACTION_TYPE_MAX; ++type) {
            auto item = std::make_shared<ResActionItem>(MIN_RESOURCE_ID);
            item->resAction = CreateResAction(DEFAULT_END_TIME, type);
            wrap.DoFreqActionPack(item);
        }
    }

    void TestStateTransitions(SocPerfThreadWrap& wrap)
    {
        wrap.UpdatePowerLimitBoostFreq(true);
        wrap.UpdatePowerLimitBoostFreq(false);
        wrap.UpdatePowerLimitBoostFreq(true);

        wrap.UpdateThermalLimitBoostFreq(true);
        wrap.UpdateThermalLimitBoostFreq(false);
        wrap.UpdateThermalLimitBoostFreq(true);

        wrap.SetWeakInteractionStatus(true);
        wrap.SetWeakInteractionStatus(false);
        wrap.SetWeakInteractionStatus(true);
    }

    void TestBasicOperations(SocPerfThreadWrap& wrap, const uint8_t* data, size_t size)
    {
        wrap.InitResourceNodeInfo();

        bool boostFlag = (data[DATA_INDEX_ZERO] % TWO) == BOUNDARY_ONE;
        wrap.UpdatePowerLimitBoostFreq(boostFlag);
        wrap.UpdateThermalLimitBoostFreq(!boostFlag);
        wrap.SetWeakInteractionStatus(boostFlag);

        if (size >= RESACTION_DATA_SIZE) {
            int32_t resId = *reinterpret_cast<const int32_t*>(data);
            int64_t value = *reinterpret_cast<const int64_t*>(data + sizeof(int32_t));

            auto item = std::make_shared<ResActionItem>(resId);
            item->resAction = CreateResAction(value, ACTION_TYPE_PERF);
            wrap.DoFreqActionPack(item);

            int32_t eventId = static_cast<int32_t>(data[DATA_INDEX_ZERO]);
            wrap.UpdateLimitStatus(eventId, item->resAction, resId);
            wrap.PostDelayTask(item);
        }

        wrap.ClearAllAliveRequest();
    }

    bool RunFuzzTest(const uint8_t* data, size_t size)
    {
        if (data == nullptr || size < MIN_DATA_SIZE) {
            return false;
        }

        SocPerfThreadWrap threadWrap;
        uint8_t testCase = data[DATA_INDEX_ZERO] % TEST_CASE_COUNT;

        switch (testCase) {
            case TEST_BASIC_OPERATIONS:
                TestBasicOperations(threadWrap, data, size);
                break;
            case TEST_BOUNDARY_RES_IDS:
                threadWrap.InitResourceNodeInfo();
                TestBoundaryResIds(threadWrap);
                break;
            case TEST_BOUNDARY_VALUES:
                threadWrap.InitResourceNodeInfo();
                TestBoundaryValues(threadWrap);
                break;
            case TEST_ACTION_TYPES:
                threadWrap.InitResourceNodeInfo();
                TestActionTypes(threadWrap);
                break;
            case TEST_STATE_TRANSITIONS:
            default:
                threadWrap.InitResourceNodeInfo();
                TestStateTransitions(threadWrap);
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

