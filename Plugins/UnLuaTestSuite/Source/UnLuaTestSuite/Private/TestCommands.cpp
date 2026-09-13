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

#if WITH_DEV_AUTOMATION_TESTS

#include "TestCommands.h"
#include "UObject/GarbageCollection.h"

namespace UnLuaTestSuite
{
    FOpenMapLatentCommand::FOpenMapLatentCommand(FString MapName, bool bForceReload)
        : MapName(MapName), bForceReload(bForceReload)
    {
        LoadMap();
    }

    bool FOpenMapLatentCommand::Update()
    {
#if WITH_EDITOR
        const UWorld* PlayWorld = GEditor ? GEditor->PlayWorld : nullptr;
        if (!PlayWorld || !PlayWorld->AreActorsInitialized())
            return false;

        const FString LoadedMap = UWorld::StripPIEPrefixFromPackageName(
            PlayWorld->GetOutermost()->GetName(), PlayWorld->StreamingLevelsPrefix);
        return LoadedMap == MapName;
#else
        return true;
#endif
    }

    void FOpenMapLatentCommand::LoadMap()
    {
#if WITH_EDITOR
        // AutomationLoadMap owns the UE-version-specific map and PIE lifecycle,
        // including deferred startup and lifetime management of play settings.
        GEditor->AutomationLoadMap(MapName, bForceReload, nullptr);
#endif
    }

    bool FEndPlayMapCommand::Update()
    {
#if WITH_EDITOR
        if (!GEditor)
            return true;

        if (!bEndRequested && GEditor->PlayWorld)
        {
            // A latent command can run from within the active play world. Queue the
            // shutdown and wait for it instead of tearing PIE down reentrantly.
            GEditor->RequestEndPlayMap();
            bEndRequested = true;
            return false;
        }

        if (GEditor->PlayWorld != nullptr || GEditor->ShouldEndPlayMap())
            return false;

        if (!bGarbageCollected)
        {
            // Map tests create and destroy PIE worlds back-to-back. Fully purge the
            // completed session before another test unloads its editor map.
            CollectGarbage(RF_NoFlags, true);
            bGarbageCollected = true;
            return false;
        }

        return true;
#else
        return true;
#endif
    }
}

#endif
