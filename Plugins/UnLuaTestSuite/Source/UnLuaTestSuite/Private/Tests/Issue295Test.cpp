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

#include "TestCommands.h"
#include "UnLuaTestCommon.h"
#include "Editor.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

BEGIN_TESTSUITE(FIssue295Test, TEXT("UnLua.Regression.Issue295 动态绑定的UMG对象，在切换地图回调Destruct导致崩溃"))

    bool FIssue295Test::RunTest(const FString& Parameters)
    {
        const auto MapName1 = TEXT("/UnLuaTestSuite/Tests/Regression/Issue295/Issue295_1");
        const auto MapName2 = TEXT("/UnLuaTestSuite/Tests/Regression/Issue295/Issue295_2");

        ADD_LATENT_AUTOMATION_COMMAND(FOpenMapLatentCommand(MapName1))
        ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([this] {
            const auto World = GEditor->PlayWorld;
            if (!World)
            {
                AddError(TEXT("Issue295 requires an active PIE world."));
                return true;
            }

            const auto L = UnLua::GetState();
            UnLua::PushUObject(L, World);
            lua_setglobal(L, "GWorld");

            const char* Chunk = R"(
            local UMGClass = UE.UClass.Load('/UnLuaTestSuite/Tests/Regression/Issue295/UnLuaTestUMG_Issue295.UnLuaTestUMG_Issue295_C') 
            local Outer = GWorld
            
            local UMG1 = NewObject(UMGClass, Outer, 'UMG1', 'Tests.Regression.Issue295.TestUMG')
            UMG1:AddToViewport()
            
            local UMG2 = NewObject(UMGClass, Outer, 'UMG2', 'Tests.Regression.Issue295.TestUMG')
            UMG2:AddToViewport()
            )";
            UnLua::RunChunk(L, Chunk);

            lua_gc(L, LUA_GCCOLLECT, 0);
            CollectGarbage(RF_NoFlags, true);
            return true;
            }));
        ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([MapName2] {
            // The regression is the Destruct callback during a map transition.
            // Travel inside the already-running PIE session; scheduling a second
            // AutomationLoadMap while the test is being constructed races its
            // deferred PIE startup commands on UE 5.8.
            if (GEditor->PlayWorld)
                GEditor->PlayWorld->ServerTravel(MapName2);
            return true;
            }));
        ADD_LATENT_AUTOMATION_COMMAND(FEngineWaitLatentCommand(0.5));
        ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([this] {
            const auto World = GEditor->PlayWorld;
            if (!World)
            {
                AddError(TEXT("Issue295 map travel did not leave an active PIE world."));
                return true;
            }

            const auto L = UnLua::GetState();
            UnLua::PushUObject(L, World);
            lua_setglobal(L, "GWorld");

            const char* Chunk = R"(
            local UMGClass = UE.UClass.Load('/UnLuaTestSuite/Tests/Regression/Issue295/UnLuaTestUMG_Issue295.UnLuaTestUMG_Issue295_C') 
            local Outer = GWorld
            
            local UMG1 = NewObject(UMGClass, Outer, 'UMG1', 'Tests.Regression.Issue295.TestUMG')
            UMG1:AddToViewport()
            
            local UMG2 = NewObject(UMGClass, Outer, 'UMG2', 'Tests.Regression.Issue295.TestUMG')
            UMG2:AddToViewport()
            )";
            UnLua::RunChunk(L, Chunk);
            return true;
            }));
        ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
        return true;
    }

END_TESTSUITE(FRegression_Issue276)

#endif
