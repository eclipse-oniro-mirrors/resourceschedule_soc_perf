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

#include "socperf_server_fuzzer.h"
#include "socperf_fuzz_mock.h"
#include "socperf_common.h"
#include "isoc_perf.h"

namespace OHOS {
namespace SOCPERF {
namespace {
    constexpr size_t MIN_DATA_SIZE = sizeof(int32_t) + 2 * sizeof(uint8_t);
    constexpr size_t DATA_INDEX_ONE = 1;
    constexpr size_t DATA_INDEX_TWO = 2;
    constexpr int32_t FUZZ_SUCCESS = 0;
    constexpr int32_t BOUNDARY_ONE = 1;
    constexpr int32_t BOUNDARY_NEGATIVE_ONE = -1;
    constexpr size_t BOUNDARY_CMD_COUNT = 6;
    constexpr int32_t TWO = 2;
    constexpr uint32_t UNKNOWN_IPC_CODE = 0xFFFF;

    enum TestCaseIndex {
        TEST_PERF_REQUEST_IPC = 0,
        TEST_PERF_REQUEST_EX_IPC,
        TEST_LIMIT_REQUEST_IPC,
        TEST_POWER_LIMIT_BOOST_IPC,
        TEST_THERMAL_LIMIT_BOOST_IPC,
        TEST_SET_THERMAL_LEVEL_IPC,
        TEST_SET_REQUEST_STATUS_IPC,
        TEST_REQUEST_DEVICE_MODE_IPC,
        TEST_REQUEST_CMD_ID_COUNT_IPC,
        TEST_BOUNDARY_IPC,
        TEST_INVALID_TOKEN_IPC,
        TEST_UNKNOWN_CODE_IPC,
        TEST_TRUNCATED_REQUEST_IPC,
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

    // 本 fuzzer 聚焦 SocPerfStub 的 IPC 分发与参数反序列化，
    // 业务逻辑覆盖由 socperf_core_fuzzer 负责。
    void TestInvalidTokenIpc(SocperfStubTest& stub)
    {
        MessageParcel request;
        request.WriteInterfaceToken(u"OHOS.SOCPERF.InvalidToken");
        MessageParcel reply;
        MessageOption option;
        uint32_t code = static_cast<uint32_t>(ISocPerfIpcCode::COMMAND_PERF_REQUEST);
        stub.OnRemoteRequest(code, request, reply, option);
    }

    void TestUnknownCodeIpc(SocperfStubTest& stub)
    {
        MessageParcel request;
        request.WriteInterfaceToken(SocPerfStub::GetDescriptor());
        MessageParcel reply;
        MessageOption option;
        stub.OnRemoteRequest(UNKNOWN_IPC_CODE, request, reply, option);
    }

    void TestTruncatedRequestIpc(SocperfStubTest& stub)
    {
        MessageParcel request;
        request.WriteInterfaceToken(SocPerfStub::GetDescriptor());
        MessageParcel reply;
        MessageOption option;
        uint32_t code = static_cast<uint32_t>(ISocPerfIpcCode::COMMAND_PERF_REQUEST);
        stub.OnRemoteRequest(code, request, reply, option);
    }

    void TestPerfRequestIpc(SocperfStubTest& stub, int32_t cmdId)
    {
        MessageParcel request;
        request.WriteInterfaceToken(SocPerfStub::GetDescriptor());
        request.WriteInt32(cmdId);
        request.WriteString("fuzz_test");
        MessageParcel reply;
        MessageOption option;
        uint32_t code = static_cast<uint32_t>(ISocPerfIpcCode::COMMAND_PERF_REQUEST);
        stub.OnRemoteRequest(code, request, reply, option);
    }

    void TestPerfRequestExIpc(SocperfStubTest& stub, int32_t cmdId, bool onOff)
    {
        MessageParcel request;
        request.WriteInterfaceToken(SocPerfStub::GetDescriptor());
        request.WriteInt32(cmdId);
        request.WriteBool(onOff);
        request.WriteString("fuzz_test");
        MessageParcel reply;
        MessageOption option;
        uint32_t code = static_cast<uint32_t>(ISocPerfIpcCode::COMMAND_PERF_REQUEST_EX);
        stub.OnRemoteRequest(code, request, reply, option);
    }

    void TestLimitRequestIpc(SocperfStubTest& stub, int32_t clientId)
    {
        MessageParcel request;
        request.WriteInterfaceToken(SocPerfStub::GetDescriptor());
        request.WriteInt32(clientId);
        std::vector<int32_t> tags = {MIN_RESOURCE_ID, MAX_RESOURCE_ID};
        std::vector<int64_t> configs = {MAX_INT_VALUE, MIN_INT_VALUE};
        request.WriteInt32Vector(tags);
        request.WriteInt64Vector(configs);
        request.WriteString("fuzz_test");
        MessageParcel reply;
        MessageOption option;
        uint32_t code = static_cast<uint32_t>(ISocPerfIpcCode::COMMAND_LIMIT_REQUEST);
        stub.OnRemoteRequest(code, request, reply, option);
    }

    void TestPowerLimitBoostIpc(SocperfStubTest& stub, bool onOff)
    {
        MessageParcel request;
        request.WriteInterfaceToken(SocPerfStub::GetDescriptor());
        request.WriteBool(onOff);
        request.WriteString("fuzz_test");
        MessageParcel reply;
        MessageOption option;
        uint32_t code = static_cast<uint32_t>(ISocPerfIpcCode::COMMAND_POWER_LIMIT_BOOST);
        stub.OnRemoteRequest(code, request, reply, option);
    }

    void TestThermalLimitBoostIpc(SocperfStubTest& stub, bool onOff)
    {
        MessageParcel request;
        request.WriteInterfaceToken(SocPerfStub::GetDescriptor());
        request.WriteBool(onOff);
        request.WriteString("fuzz_test");
        MessageParcel reply;
        MessageOption option;
        uint32_t code = static_cast<uint32_t>(ISocPerfIpcCode::COMMAND_THERMAL_LIMIT_BOOST);
        stub.OnRemoteRequest(code, request, reply, option);
    }

    void TestSetThermalLevelIpc(SocperfStubTest& stub, int32_t level)
    {
        MessageParcel request;
        request.WriteInterfaceToken(SocPerfStub::GetDescriptor());
        request.WriteInt32(level);
        MessageParcel reply;
        MessageOption option;
        uint32_t code = static_cast<uint32_t>(ISocPerfIpcCode::COMMAND_SET_THERMAL_LEVEL);
        stub.OnRemoteRequest(code, request, reply, option);
    }

    void TestSetRequestStatusIpc(SocperfStubTest& stub, bool status)
    {
        MessageParcel request;
        request.WriteInterfaceToken(SocPerfStub::GetDescriptor());
        request.WriteBool(status);
        request.WriteString("fuzz_test");
        MessageParcel reply;
        MessageOption option;
        uint32_t code = static_cast<uint32_t>(ISocPerfIpcCode::COMMAND_SET_REQUEST_STATUS);
        stub.OnRemoteRequest(code, request, reply, option);
    }

    void TestRequestDeviceModeIpc(SocperfStubTest& stub, const std::string& mode, bool status)
    {
        MessageParcel request;
        request.WriteInterfaceToken(SocPerfStub::GetDescriptor());
        request.WriteString(mode);
        request.WriteBool(status);
        MessageParcel reply;
        MessageOption option;
        uint32_t code = static_cast<uint32_t>(ISocPerfIpcCode::COMMAND_REQUEST_DEVICE_MODE);
        stub.OnRemoteRequest(code, request, reply, option);
    }

    void TestRequestCmdIdCountIpc(SocperfStubTest& stub)
    {
        MessageParcel request;
        request.WriteInterfaceToken(SocPerfStub::GetDescriptor());
        request.WriteString("fuzz_test");
        MessageParcel reply;
        MessageOption option;
        uint32_t code = static_cast<uint32_t>(ISocPerfIpcCode::COMMAND_REQUEST_CMD_ID_COUNT);
        stub.OnRemoteRequest(code, request, reply, option);
    }

    void TestBoundaryIpc(SocperfStubTest& stub)
    {
        int32_t boundaryCmds[BOUNDARY_CMD_COUNT] = {
            MIN_RESOURCE_ID, MAX_RESOURCE_ID,
            MIN_RESOURCE_ID - BOUNDARY_ONE, MAX_RESOURCE_ID + BOUNDARY_ONE,
            BOUNDARY_NEGATIVE_ONE, MAX_INT32_VALUE
        };
        for (size_t i = 0; i < BOUNDARY_CMD_COUNT; ++i) {
            TestPerfRequestIpc(stub, boundaryCmds[i]);
            TestPerfRequestExIpc(stub, boundaryCmds[i], true);
            TestPerfRequestExIpc(stub, boundaryCmds[i], false);
        }
    }

    void DispatchIpcCase(SocperfStubTest& stub, uint8_t testCase, int32_t value, bool flag)
    {
        switch (testCase) {
            case TEST_PERF_REQUEST_IPC:
                TestPerfRequestIpc(stub, value);
                break;
            case TEST_PERF_REQUEST_EX_IPC:
                TestPerfRequestExIpc(stub, value, flag);
                break;
            case TEST_LIMIT_REQUEST_IPC:
                TestLimitRequestIpc(stub, value);
                break;
            case TEST_POWER_LIMIT_BOOST_IPC:
                TestPowerLimitBoostIpc(stub, flag);
                break;
            case TEST_THERMAL_LIMIT_BOOST_IPC:
                TestThermalLimitBoostIpc(stub, flag);
                break;
            case TEST_SET_THERMAL_LEVEL_IPC:
                TestSetThermalLevelIpc(stub, value);
                break;
            case TEST_SET_REQUEST_STATUS_IPC:
                TestSetRequestStatusIpc(stub, flag);
                break;
            case TEST_REQUEST_DEVICE_MODE_IPC:
                TestRequestDeviceModeIpc(stub, "test_mode", flag);
                break;
            case TEST_REQUEST_CMD_ID_COUNT_IPC:
                TestRequestCmdIdCountIpc(stub);
                break;
            case TEST_INVALID_TOKEN_IPC:
                TestInvalidTokenIpc(stub);
                break;
            case TEST_UNKNOWN_CODE_IPC:
                TestUnknownCodeIpc(stub);
                break;
            case TEST_TRUNCATED_REQUEST_IPC:
                TestTruncatedRequestIpc(stub);
                break;
            case TEST_BOUNDARY_IPC:
            default:
                TestBoundaryIpc(stub);
                break;
        }
    }

    bool RunFuzzTest(const uint8_t* data, size_t size)
    {
        if (data == nullptr || size < MIN_DATA_SIZE) {
            return false;
        }

        SocperfStubTest stub;
        int32_t value = ReadInt32(data);
        bool flag = (data[size - DATA_INDEX_TWO] % TWO) == BOUNDARY_ONE;
        uint8_t testCase = data[size - DATA_INDEX_ONE] % TEST_CASE_COUNT;
        DispatchIpcCase(stub, testCase, value, flag);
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

