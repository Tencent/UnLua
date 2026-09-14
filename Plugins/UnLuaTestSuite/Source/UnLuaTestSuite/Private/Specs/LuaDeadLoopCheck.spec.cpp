// Tencent is pleased to support the open source community by making UnLua available.
// 
// Copyright (C) 2019 Tencent. All rights reserved.
//
// Licensed under the MIT License (the "License"); 
// you may not use this file except in compliance with the License. You may obtain a copy of the License at
//
// http://opensource.org/licenses/MIT
//
// Unless required by applicable law or agreed to in writing, 
// software distributed under the License is distributed on an "AS IS" BASIS, 
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied. 
// See the License for the specific language governing permissions and limitations under the License.

#include "UnLuaTestHelpers.h"
#include "UnLuaModule.h"
#include "UnLuaSettings.h"
#include "UnLuaTemplate.h"
#include "HAL/RunnableThread.h"
#include "HAL/ThreadManager.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
    int32 CountDeadLoopCheckThreads()
    {
        int32 Count = 0;
        FThreadManager::Get().ForEachThread([&Count](uint32, FRunnableThread* Thread)
        {
            if (Thread->GetThreadName() == TEXT("LuaDeadLoopCheck"))
                ++Count;
        });
        return Count;
    }
}

BEGIN_DEFINE_SPEC(FLuaDeadLoopCheckSpec, "UnLua.Settings", EAutomationTestFlags::ProductFilter | EAutomationTestFlags_ApplicationContextMask)

    int32 SavedTimeout = 0;

    virtual bool SuppressLogWarnings() override
    {
        return true;
    }

END_DEFINE_SPEC(FLuaDeadLoopCheckSpec)

void FLuaDeadLoopCheckSpec::Define()
{
    Describe(TEXT("DeadLoopCheck"), [this]()
    {
        BeforeEach(EAsyncExecution::TaskGraphMainThread, [this]()
        {
            SavedTimeout = GetDefault<UUnLuaSettings>()->DeadLoopCheck;
        });

        AfterEach(EAsyncExecution::TaskGraphMainThread, [this]()
        {
            UnLua::Shutdown();
            auto& Settings = *GetMutableDefault<UUnLuaSettings>();
            Settings.DeadLoopCheck = SavedTimeout;
        });

        It(TEXT("Does not create watchdog threads when disabled"), EAsyncExecution::TaskGraphMainThread, [this]()
        {
            GetMutableDefault<UUnLuaSettings>()->DeadLoopCheck = 0;
            UnLua::Startup();
            const auto InitialThreads = CountDeadLoopCheckThreads();
            for (int32 Index = 0; Index < 16; ++Index)
            {
                UnLua::FLuaEnv Env;
                Env.DoString("return true");
                TestEqual(TEXT("Disabled watchdog thread count"), CountDeadLoopCheckThreads(), InitialThreads);
            }
            TestEqual(TEXT("Thread count after destroying environments"), CountDeadLoopCheckThreads(), InitialThreads);
        });

        It(TEXT("Stops watchdog threads when environments are destroyed"), EAsyncExecution::TaskGraphMainThread, [this]()
        {
            GetMutableDefault<UUnLuaSettings>()->DeadLoopCheck = 1;
            UnLua::Startup();
            const auto InitialThreads = CountDeadLoopCheckThreads();
            for (int32 Index = 0; Index < 16; ++Index)
            {
                {
                    UnLua::FLuaEnv Env;
                    Env.DoString("return true");
                    TestEqual(TEXT("One watchdog per active environment"), CountDeadLoopCheckThreads(), InitialThreads + 1);
                }
                TestEqual(TEXT("Watchdog has stopped before destruction returns"), CountDeadLoopCheckThreads(), InitialThreads);
            }
        });

        It(TEXT("设置防止无限循环的超时时间"), EAsyncExecution::TaskGraphMainThread, [this]()
        {
            auto& Settings = *GetMutableDefault<UUnLuaSettings>();
            Settings.DeadLoopCheck = 1;

            UnLua::Startup();

            const auto Env = IUnLuaModule::Get().GetEnv();
            AddExpectedError(TEXT("timeout"), EAutomationExpectedErrorFlags::Contains);
            const auto Chunk = R"(
                local count = 0
                while true do
                    count = count + 1
                end
            )";
            Env->DoString(Chunk);
        });
    });
}

#endif
