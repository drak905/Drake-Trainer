-- MOTD_Trainer v1.0.0 - Mark of the Deep (UE 5.6.1, Epic) in-game trainer, UE4SS Lua mod.
-- Single-player only. No game files are modified; everything happens in memory.
-- It calls the game's own cheat library (BP_CheatFunctionLibrary) and save helpers (BaseSaveStatics) wherever it can.
local VERSION = "1.0.0"
local function script_dir()
    local s = debug.getinfo(1, "S").source:sub(2)
    return s:match("(.*[\\/])") or ""
end
local DIR = script_dir()
local function log(s) print("[MOTD_Trainer] " .. s .. "\n") end
-- IsValid() on a userdata whose UObject was destroyed during a level change can itself raise; treat that as invalid.
local function valid(o)
    if o == nil then return false end
    local ok, v = pcall(function() return o:IsValid() end)
    return ok and v == true
end

local ok_cfg, CFG = pcall(dofile, DIR .. "config.lua")
if not ok_cfg or type(CFG) ~= "table" then log("config.lua failed: " .. tostring(CFG)); return end
do   -- fill anything missing from an old / hand-edited config with the shipped defaults
    local DEF = { god = "F1", money = "F2", rich = "F3", jump = "F4", speed = "F5", map = "F6", sp = "F7", heal = "F8",
        unlock = "F9", kill = "F10", hud = "F11", jump_press = "J" }
    CFG.keys = CFG.keys or {}
    for k, v in pairs(DEF) do if CFG.keys[k] == nil then CFG.keys[k] = v end end
    CFG.money_big = CFG.money_big or 5000
    CFG.money_floor = CFG.money_floor or 99999
    CFG.item_floor = CFG.item_floor or 99
    CFG.speed_mult = CFG.speed_mult or 2.0
    CFG.jump_force = CFG.jump_force or 1300.0
    CFG.kill_radius = CFG.kill_radius or 2500.0
    CFG.startup_delay = CFG.startup_delay or 8.0
    CFG.hud_x, CFG.hud_y = CFG.hud_x or 20.0, CFG.hud_y or 190.0
    CFG.hud = CFG.hud or {}
    if CFG.show_hud == nil then CFG.show_hud = true end
end

local T0 = os.clock()
local function ready() return os.clock() - T0 >= CFG.startup_delay end
local S = { god = false, speed = false, jump = false, rich = false, map = false, sp = false, hud = CFG.show_hud }
local T = { jumps = 0, god_blocked = 0, speed_base = nil }      -- telemetry (read by the dev harness)
_G.MOTD = { S = S, T = T, CFG = CFG, log = log, valid = valid }

---------------------------------------------------------------- game object helpers
local PLAYER
-- a pawn that is still being built / torn down (level load) has no components yet: calling game functions on it can crash the game
local function pawn_ready(p)
    if not valid(p) then return false end
    local ok, r = pcall(function()
        return valid(p.BPC_MovementComponent) and valid(p.CharacterMovement) and valid(p:GetController())
    end)
    return ok and r == true
end
local function player()
    if PLAYER and pawn_ready(PLAYER) then return PLAYER end
    PLAYER = nil
    local all = FindAllOf("BP_PlayerCharacter_C")
    for _, c in ipairs(all or {}) do
        if valid(c) and not c:GetFullName():find("Default__", 1, true) and pawn_ready(c) then PLAYER = c; return c end
    end
    return nil
end
local BS
local function bs()
    if valid(BS) then return BS end
    BS = StaticFindObject("/Script/MarkOfTheDeep.Default__BaseSaveStatics")
    return valid(BS) and BS or nil
end
-- The game's cheat library is a plain UObject. It is not rooted, so Unreal's garbage collector frees it between frames:
-- always construct a fresh one and use it at once (a kept reference crashed the game in testing).
local function newlib()
    local cls = StaticFindObject("/Game/__Project/Core/Characters/Player/Cheats/BP_CheatFunctionLibrary.BP_CheatFunctionLibrary_C")
    local ctrl = FindFirstOf("PlayerController_Mult_C")
    if not valid(cls) or not valid(ctrl) then return nil end
    local ok, lib = pcall(StaticConstructObject, cls, ctrl)
    if ok and valid(lib) then return lib end
    return nil
end
local function is_paused()
    local ok, r = pcall(function()
        local gs = StaticFindObject("/Script/Engine.Default__GameplayStatics")
        return gs:IsGamePaused(player():GetWorld())
    end)
    return ok and r == true
end
local function pdata()
    local pc, b = player(), bs()
    if not (pc and b) then return nil end
    local ok, pd = pcall(function() return b:GetCurrentSaveGame(pc).PlayerData end)
    if ok then return pd end
    return nil
end
-- The live gold value is CoreGameInstance.CurrentGold (the save's PlayerData.CurrentGold is only refreshed when the game saves).
local function gold_now()
    local gi = FindFirstOf("CoreGameInstance")
    if not valid(gi) then return nil end
    local ok, v = pcall(function() return gi.CurrentGold end)
    return ok and v or nil
end

---------------------------------------------------------------- God Mode
-- All of the player's HP loss goes through CoreGameInstance:DecreaseCurrentHP (damage, hazards, bosses). With God Mode on the
-- amount is set to 0 before the function runs: no damage, no death, nothing written to the save. The hurt animation still plays.
local GOD = { hooked = false }
local function install_god_hooks()
    if GOD.hooked then return end
    GOD.hooked = true
    local ok1 = pcall(RegisterHook, "/Script/MarkOfTheDeep.CoreGameInstance:DecreaseCurrentHP", function(self, Value)
        if S.god then
            pcall(function() if Value:get() > 0 then T.god_blocked = T.god_blocked + 1 end; Value:set(0.0) end)
        end
    end)
    -- UpdateCurrentHP sets the HP to the given value (it is how the game writes HP directly): never let it go below the current HP
    local ok2 = pcall(RegisterHook, "/Script/MarkOfTheDeep.CoreGameInstance:UpdateCurrentHP", function(self, Value)
        if S.god then
            pcall(function()
                local cur = self:get().CurrentHp
                if Value:get() < cur then T.god_blocked = T.god_blocked + 1; Value:set(cur) end
            end)
        end
    end)
    GOD.ok = ok1 and ok2
    log("God Mode hooks installed: " .. tostring(GOD.ok))
end

-- with God Mode on, a damaged HP bar is filled up again (cosmetic; the hooks above already stop all loss)
local function god_refill()
    local gi = FindFirstOf("CoreGameInstance")
    local pc = player()
    if not valid(gi) or not pc then return end
    local dead = false
    pcall(function() dead = pc.bIsDead == true end)
    local cur, max = gi.CurrentHp, gi.MaxHp
    if not dead and type(cur) == "number" and type(max) == "number" and max > 0 and cur < max then
        pcall(function() gi:IncreaseCurrentHP(max - cur, {}) end)
    end
end

---------------------------------------------------------------- feature actions
local function apply_speed()
    local pc = player(); if not pc then return end
    local mv = pc.BPC_MovementComponent
    if not valid(mv) then return end
    local cur = mv.MoveSpeed
    if not S.speed then return end
    -- The game resets the walk speed to its base value on every level load (and some actions change it for a moment).
    -- Remember the base once, and set base * multiplier whenever the value is back at the base.
    if not T.speed_base then T.speed_base = cur end
    T.speed_target = T.speed_base * CFG.speed_mult
    if math.abs(cur - T.speed_base) < 0.5 then
        pcall(function() pc:SetNewMoveSpeed(T.speed_target) end)
    end
end
local function speed_off()
    local pc = player()
    -- the game's own ResetMovespeed() does not undo SetNewMoveSpeed, so put the remembered base value back
    if pc and T.speed_base then pcall(function() pc:SetNewMoveSpeed(T.speed_base) end) end
    T.speed_target, T.speed_base = nil, nil
end

local function add_money()
    local cur = gold_now()
    local lib = newlib()
    if not (lib and cur) then return false end
    local want = cur + CFG.money_big
    local ok = pcall(function() lib:SetGold(want) end)
    log(string.format("gold %s -> %s (%s)", tostring(cur), tostring(gold_now()), ok and "ok" or "failed"))
    return ok
end
local ITEM_FIELDS = {
    { "AbyssalOres", "SetAbyssalOres" }, { "AbyssalIngots", "SetAbyssalIngots" },
    { "WeaponParts", "SetWeaponParts" }, { "WeaponChunks", "SetWeaponChunks" },
}
local function rich_tick()
    local pc, b, pd = player(), bs(), pdata()
    if not (pc and b and pd) then return end
    local gold = gold_now()
    if gold and gold < CFG.money_floor then
        local lib = newlib()
        if lib then pcall(function() lib:SetGold(CFG.money_floor) end) end
    end
    for _, f in ipairs(ITEM_FIELDS) do
        local okr, v = pcall(function() return pd[f[1]] end)
        if okr and type(v) == "number" and v < CFG.item_floor then
            pcall(function() b[f[2]](b, pc, CFG.item_floor, false) end)
        end
    end
end
local function full_heal()
    local pc = player(); if not pc then return false end
    pcall(function() pc:FullRecover() end)
    return true
end
local function unlock_all()
    local lib = newlib(); if not lib then return false end
    pcall(function() lib:SetAllAbilities(true) end)
    local lib2 = newlib()
    if lib2 then pcall(function() lib2:SetAllFirearms(true) end) end
    local lib3 = newlib()
    if lib3 then pcall(function() lib3:UnlockAllTrinkets() end) end
    log("abilities, firearms and trinkets unlocked")
    return true
end
local function kill_nearby()
    local lib = newlib(); if not lib then return false end
    local ok = pcall(function() lib:KillNearbyEnemies(CFG.kill_radius) end)
    return ok
end
local function apply_sp()
    local pc = player(); if not pc then return end
    pcall(function() pc:SetRegenSpCheat(S.sp) end)
end

-- Unlimited jump: while ON, the jump key launches the player upward, on the ground or in the air, as often as pressed.
local function do_jump()
    if not S.jump or not ready() or is_paused() then return end
    local pc = player(); if not pc then return end
    local dead = false
    pcall(function() dead = pc.bIsDead == true end)
    if dead then return end
    local ok = pcall(function() pc:LaunchCharacter({ X = 0.0, Y = 0.0, Z = CFG.jump_force }, false, true) end)
    if ok then T.jumps = T.jumps + 1 end
end

-- Show all map: the world map hides every area the player has not reached yet. With this ON all areas and their
-- connections are made visible whenever the map is open. The save is not changed.
local function map_tick()
    local icons = FindAllOf("WE_MapAreaIcon_C")
    if not icons then return end
    local n = 0
    for _, ic in ipairs(icons) do
        if valid(ic) then
            local full = ic:GetFullName()
            if not full:find("WS_PlayerMap.WS_PlayerMap_C:WidgetTree", 1, true) then     -- skip the class templates
                local okv, vis = pcall(function() return ic:GetVisibility() end)
                if okv and vis ~= 4 then
                    pcall(function() ic:SetVisibility(4) end)
                    local conns = ic.Connections
                    for j = 1, (conns and #conns or 0) do
                        local c = conns[j]
                        if valid(c) then pcall(function() c:SetVisibility(4) end) end
                    end
                    n = n + 1
                end
            end
        end
    end
    if n > 0 then T.map_shown = (T.map_shown or 0) + n end
end
local function map_restore()
    -- nothing to undo: the game re-evaluates every area when the map is opened again
end

---------------------------------------------------------------- HUD
local NICE = { PAGE_UP = "PgUp", PAGE_DOWN = "PgDn", INS = "Ins", DEL = "Del", HOME = "Home", END = "End" }
local function nice_key(v) return (v:gsub("[%u_]+", function(s) return NICE[s] or s end)) end
local function with_commas(n)
    local s = string.format("%d", math.floor(n + 0.5))
    local r = s:reverse():gsub("(%d%d%d)", "%1,"):reverse()
    return (r:gsub("^,", ""))
end
local function active_count()
    local n = 0
    for _, k in ipairs({ "god", "sp", "jump", "speed", "rich", "map" }) do if S[k] then n = n + 1 end end
    return n
end
local function hud_model()
    local K = {}
    for k, v in pairs(CFG.keys) do K[k] = nice_key(v) end
    local function tog(id, key, label, on, text)
        return { id = id, key = key, label = label, on = on, text = text or (on and "ON" or "OFF"), tone = on and "on" or "off" }
    end
    local function act(id, key, label, text) return { id = id, key = key, label = label, on = false, text = text or "USE", tone = "action" } end
    local R = {
        god = tog("god", K.god, "God Mode", S.god),
        sp = tog("sp", K.sp, "Infinite SP (Soul)", S.sp),
        heal = act("heal", K.heal, "Full Heal"),
        kill = act("kill", K.kill, "Kill Nearby Enemies"),
        jump = tog("jump", K.jump, "Unlimited Jump", S.jump),
        speed = tog("speed", K.speed, "Move Speed", S.speed, (S.speed and "ON" or "OFF") .. string.format(" x%.1f", CFG.speed_mult)),
        rich = tog("rich", K.rich, "Unlimited Money & Items", S.rich),
        money = act("money", K.money, "Add Money (+" .. with_commas(CFG.money_big) .. ")", "+" .. with_commas(CFG.money_big)),
        unlock = act("unlock", K.unlock, "Unlock All Abilities"),
        map = tog("map", K.map, "Show Full Map", S.map),
    }
    R.jump.sub = "[" .. K.jump_press .. "] jump"
    local model = {
        title = "MARK OF THE DEEP TRAINER " .. VERSION,
        hint = "[" .. K.hud .. "] Hide",
        mini_title = "MOTD TRAINER " .. VERSION,
        active = active_count(),
        sections = {
            { name = "SURVIVAL", rows = { R.god, R.sp, R.heal, R.kill } },
            { name = "MOVEMENT", rows = { R.jump, R.speed } },
            { name = "RESOURCES", rows = { R.rich, R.money, R.unlock } },
            { name = "MAP", rows = { R.map } },
        },
        byid = R,
        footer_on = false,
        footer = "Single-player only. Offline.",
    }
    model.mini_hint = string.format("[%s Show] (%d Active)", K.hud, model.active)
    return model
end

local POS_FILE = DIR .. "hud_pos.txt"
local HUDPOS = { x = CFG.hud_x, y = CFG.hud_y }
do
    local f = io.open(POS_FILE, "r")
    if f then
        local s = f:read("a"); f:close()
        local x, y = s:match("(-?[%d%.]+)%s+(-?[%d%.]+)")
        if x and y then HUDPOS.x, HUDPOS.y = tonumber(x), tonumber(y) end
    end
end

local ACTIONS = {}
local HUD = nil
do
    local okh, factory = pcall(dofile, DIR .. "hud.lua")
    if okh and type(factory) == "function" then
        local okc, api = pcall(factory, {
            cfg = CFG.hud, valid = valid, log = log, pos = HUDPOS,
            on_click = function(id) local fn = ACTIONS[id]; if fn and ready() then pcall(fn) end end,
            on_collapse = function() S.hud = false end,
            on_expand = function() S.hud = true end,
            on_moved = function() end,
        })
        if okc then HUD = api else log("hud init failed: " .. tostring(api)) end
    else
        log("hud.lua failed to load: " .. tostring(factory))
    end
end
local HUD_ERR = 0
local function hud_refresh()
    if not HUD then return end
    local pc = player()
    local ok, e = pcall(function()
        if not pc or not ready() then
            local st = HUD.state()
            if st and valid(st.widget) then st.widget:SetVisibility(1) end
            return
        end
        HUD.refresh(hud_model(), S.hud)
        local st = HUD.state()
        if st and valid(st.widget) then st.widget:SetVisibility(3) end
    end)
    if not ok then
        HUD_ERR = HUD_ERR + 1
        if HUD_ERR <= 3 then log("HUD error: " .. tostring(e)) end
        if HUD_ERR >= 5 then pcall(HUD.destroy); HUD = nil end
    end
end

---------------------------------------------------------------- toggles + keys
local function toggle(name)
    S[name] = not S[name]
    log(name .. " -> " .. tostring(S[name]))
    if name == "speed" then if S.speed then apply_speed() else speed_off() end
    elseif name == "sp" then apply_sp()
    elseif name == "map" then if S.map then map_tick() end
    end
    hud_refresh()
end
ACTIONS.god = function() toggle("god") end
ACTIONS.sp = function() toggle("sp") end
ACTIONS.jump = function() toggle("jump") end
ACTIONS.speed = function() toggle("speed") end
ACTIONS.rich = function() toggle("rich") end
ACTIONS.map = function() toggle("map") end
ACTIONS.heal = function() full_heal(); hud_refresh() end
ACTIONS.kill = function() kill_nearby(); hud_refresh() end
ACTIONS.money = function() add_money(); hud_refresh() end
ACTIONS.unlock = function() unlock_all(); hud_refresh() end
ACTIONS.hud = function() S.hud = not S.hud; hud_refresh() end
_G.MOTD.ACTIONS = ACTIONS

local function bind(action, keyname, fn)
    local key = Key[keyname]
    if not key then log("unknown key for " .. action .. ": " .. tostring(keyname)); return end
    RegisterKeyBind(key, function()
        ExecuteInGameThread(function()
            if not ready() then return end
            if action ~= "hud" and not player() then return end
            local ok, e = pcall(fn)
            if not ok then log(action .. " error: " .. tostring(e)) end
        end)
    end)
end
for _, a in ipairs({ "god", "money", "rich", "jump", "speed", "map", "sp", "heal", "unlock", "kill", "hud" }) do
    bind(a, CFG.keys[a], ACTIONS[a])
end
bind("jump_press", CFG.keys.jump_press, do_jump)

---------------------------------------------------------------- background loops
install_god_hooks()
local tick = 0
LoopAsync(500, function()
    tick = tick + 1
    ExecuteInGameThread(function()
        if not ready() then return end
        local pc = player()
        if pc then
            if S.god then pcall(god_refill) end
            if S.speed then pcall(apply_speed) end
            if S.rich and tick % 2 == 0 then pcall(rich_tick) end
            if S.map then pcall(map_tick) end
            if S.sp and tick % 4 == 0 then pcall(apply_sp) end
        end
        hud_refresh()
    end)
    return false
end)

-- developer harness (not shipped): runs Lua dropped into a scratch folder, used for live testing
do
    local f = io.open(DIR .. "dev.lua", "r")
    if f then f:close(); local ok, e = pcall(dofile, DIR .. "dev.lua"); if not ok then log("dev.lua failed: " .. tostring(e)) end end
end
log("MOTD_Trainer " .. VERSION .. " loaded. [" .. CFG.keys.hud .. "] hides the panel.")
