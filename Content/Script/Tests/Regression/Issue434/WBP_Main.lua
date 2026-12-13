local M = UnLua.Class()

function M:Construct()
    self.Counter = 0
    for i = 1, 3 do
        local Entry = self.DynamicEntryBox_List:BP_CreateEntry()
        Entry:InitState(self, ("Result" .. i))
    end

    -- Broadcast from a world timer instead of the widget's Tick event: Slate only ticks widgets it paints,
    -- so Tick never fires when the PIE window has no visible area (which happens in headless test runs).
    self.TimerHandle = UE.UKismetSystemLibrary.K2_SetTimerDelegate({ self, M.OnTimer }, 0.02, true)
end

function M:Destruct()
    UE.UKismetSystemLibrary.K2_ClearAndInvalidateTimerHandle(self, self.TimerHandle)
end

function M:OnTimer()
    self.Counter = self.Counter + 1
    self.TestDelegate:Broadcast(self.Counter)
end

return M
