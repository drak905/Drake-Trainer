-- SM2_Trainer v1.0.0 - The Smurfs 2: The Prisoner of the Green Stone (UE 4.27 GOG, UE4SS Lua)
-- Offline single-player only. Zero vanilla game files modified.
local VERSION = "1.0.0"
local function script_dir()
    local s = debug.getinfo(1, "S").source:sub(2)
    return s:match("(.*[\\/])") or ""
end
local DIR = script_dir()
local function log(s) print("[SM2_Trainer] " .. s .. "\n") end
local function valid(o)
    if o == nil then return false end
    local ok, v = pcall(function() return o:IsValid() end)
    return ok and v == true
end

local ok_cfg, CFG = pcall(dofile, DIR .. "config.lua")
if not ok_cfg or type(CFG) ~= "table" then log("config.lua failed: " .. tostring(CFG)); return end
do
    local DEF = { god = "F1", money = "F2", rich = "F3", jump = "F4", speed = "F5", map = "F6", ohk = "F7", weapon = "F8", heal = "F9", kill = "F10", hud = "F11" }
    CFG.keys = CFG.keys or {}
    for k, v in pairs(DEF) do if CFG.keys[k] == nil then CFG.keys[k] = v end end
    CFG.defaults = CFG.defaults or {}
    CFG.money_soft = CFG.money_soft or 10000
    CFG.money_hard = CFG.money_hard or 50
    CFG.soft_floor = CFG.soft_floor or 99999
    CFG.hard_floor = CFG.hard_floor or 999
    CFG.speed_steps = CFG.speed_steps or { 2.0, 3.0, 1.5 }
    CFG.kill_radius = CFG.kill_radius or 3500.0
    CFG.esp_max_dist_m = CFG.esp_max_dist_m or 180.0
    CFG.esp_max_items = CFG.esp_max_items or 24
    CFG.startup_delay = CFG.startup_delay or 6.0
    CFG.hud_x, CFG.hud_y = CFG.hud_x or 20.0, CFG.hud_y or 160.0
    CFG.hud = CFG.hud or {}
    if CFG.show_hud == nil then CFG.show_hud = true end
end

local T0 = os.clock()
local function ready() return os.clock() - T0 >= CFG.startup_delay end

local D = CFG.defaults
local S = {
    god = D.god == true, rich = D.rich == true, jump = D.jump == true,
    speed = D.speed == true, map = D.map == true, ohk = D.ohk == true, weapon = D.weapon == true,
    speed_idx = 1, hud = CFG.show_hud,
}
local T = {
    god_blocked = 0, ohk_hits = 0, jump_resets = 0,
    walk_base = nil, walk_target = nil,
    esp_count = 0, last_toast = nil, toast_until = 0.0,
    hooks = {},
}
_G.SM2_TRAINER = { S = S, T = T, CFG = CFG, log = log, valid = valid }

local function toast(msg)
    T.last_toast = msg
    T.toast_until = os.clock() + 4.0
    log(msg)
end

---------------------------------------------------------------- player helpers
local PC_CACHE = nil
local function player()
    if valid(PC_CACHE) then
        local ok = pcall(function() return PC_CACHE.HealthComponent end)
        if ok and valid(PC_CACHE.HealthComponent) and valid(PC_CACHE:GetController()) then return PC_CACHE end
    end
    PC_CACHE = nil
    local all = FindAllOf("SM2PlayerCharacter")
    for _, c in ipairs(all or {}) do
        if valid(c) and not c:GetFullName():find("Default__", 1, true) then
            local ok, r = pcall(function() return valid(c.HealthComponent) and valid(c:GetController()) end)
            if ok and r == true then PC_CACHE = c; return c end
        end
    end
    return nil
end

local function controller(pc)
    if not pc then pc = player() end
    if not pc then return nil end
    local ok, ctrl = pcall(function() return pc:GetPlayerController() end)
    if ok and valid(ctrl) then return ctrl end
    local ok2, ctrl2 = pcall(function() return pc:GetController() end)
    if ok2 and valid(ctrl2) then return ctrl2 end
    return nil
end

local function pstate(pc)
    if not pc then pc = player() end
    if not pc then return nil end
    local ok, ps = pcall(function() return pc.PlayerState end)
    if ok and valid(ps) then return ps end
    return FindFirstOf("SM2PlayerState")
end

local function is_player_hc(hc)
    local pc = player()
    if not (pc and valid(hc)) then return false end
    local phc = nil
    pcall(function() phc = pc.HealthComponent end)
    if valid(phc) and hc:GetAddress() == phc:GetAddress() then return true end
    return false
end

local function speed_mult() return CFG.speed_steps[S.speed_idx] or 2.0 end

---------------------------------------------------------------- Combat: God Mode + One-Hit Kill
local function install_combat_hooks()
    local ok1 = pcall(RegisterHook, "/Script/SM2.SM2HealthComponent:ApplyDamage", function(self, damage, source, feedbackIntensity, attackCanKill, ignoreImmunity, playerAttackType)
        local hc = self:get()
        if is_player_hc(hc) then
            if S.god then
                local d = 0.0
                pcall(function() d = damage:get() end)
                if d and d > 0 then T.god_blocked = T.god_blocked + 1 end
                pcall(function() damage:set(0.0) end)
                pcall(function() attackCanKill:set(false) end)
            end
        elseif S.ohk and valid(hc) then
            local inv = false
            pcall(function() inv = hc:GetIsInvulnerable() == true end)
            if not inv then
                pcall(function() damage:set(999999.0); T.ohk_hits = T.ohk_hits + 1 end)
            end
        end
    end)

    local ok2 = pcall(RegisterHook, "/Script/SM2.SM2HealthComponent:ApplyPercentageDamage", function(self, pct, source, feedbackIntensity, attackCanKill, ignoreImmunity, playerAttackType)
        local hc = self:get()
        if is_player_hc(hc) and S.god then
            T.god_blocked = T.god_blocked + 1
            pcall(function() pct:set(0.0) end)
            pcall(function() attackCanKill:set(false) end)
        end
    end)

    local ok3 = pcall(RegisterHook, "/Script/SM2.SM2HealthComponent:ApplyDelayedDamage", function(self, damage, source, feedbackIntensity, attackCanKill, ignoreImmunity, delay)
        local hc = self:get()
        if is_player_hc(hc) and S.god then
            T.god_blocked = T.god_blocked + 1
            pcall(function() damage:set(0.0) end)
            pcall(function() attackCanKill:set(false) end)
        end
    end)

    local ok4 = pcall(RegisterHook, "/Script/SM2.SM2HealthComponent:ForceKill", function(self, source, feedbackIntensity)
        -- UE4SS prehooks cannot abort C++ bodies cleanly on non-BP; combine with SetIsInvulnerable on toggle + heal check
        local hc = self:get()
        if is_player_hc(hc) and S.god then
            pcall(function() hc:SetCurrentHealthPercent(1.0) end)
        end
    end)

    T.hooks.apply_damage = ok1
    T.hooks.apply_pct = ok2
    T.hooks.apply_delayed = ok3
    T.hooks.force_kill = ok4
    log(string.format("Combat hooks: dmg=%s pct=%s del=%s kill=%s", tostring(ok1), tostring(ok2), tostring(ok3), tostring(ok4)))
end

local function apply_god_state()
    local pc = player(); if not pc then return end
    local hc = pc.HealthComponent; if not valid(hc) then return end
    pcall(function() hc.bIsInvulnerableCheatActive = S.god end)
    pcall(function() hc:SetIsInvulnerable(S.god) end)
    if S.god then
        pcall(function()
            local cur, mx = hc:GetCurrentHealth(), hc:GetMaxHealth()
            if cur and mx and mx > 0 and cur < mx then hc:SetCurrentHealthPercent(1.0) end
        end)
    end
end

---------------------------------------------------------------- Currency & Upgrades
local function add_money()
    local ps = pstate()
    if not valid(ps) then toast("Start or load a save first."); return false end
    local s0 = ps:GetSoftCurrencyValue()
    local h0 = ps:GetHardCurrencyValue()
    local ok1 = pcall(function() ps:AddCurrency(true, CFG.money_soft) end)
    local ok2 = pcall(function() ps:AddCurrency(false, CFG.money_hard) end)
    local s1 = ps:GetSoftCurrencyValue()
    local h1 = ps:GetHardCurrencyValue()
    toast(string.format("+%d Green / +%d Flora (%s -> %s)", CFG.money_soft, CFG.money_hard, tostring(s0), tostring(s1)))
    return ok1 or ok2
end

local function rich_tick()
    if not S.rich then return end
    local ps = pstate(); if not valid(ps) then return end
    local s = ps:GetSoftCurrencyValue()
    local h = ps:GetHardCurrencyValue()
    if type(s) == "number" and s < CFG.soft_floor then
        pcall(function() ps:AddCurrency(true, CFG.soft_floor - s) end)
    end
    if type(h) == "number" and h < CFG.hard_floor then
        pcall(function() ps:AddCurrency(false, CFG.hard_floor - h) end)
    end
end

---------------------------------------------------------------- Jump, Dash & Speed
local function install_movement_hooks()
    local okj = pcall(RegisterHook, "/Script/SM2.JumpComponent:DecreaseRemainingJumps", function(self)
        if not S.jump then return end
        local jc = self:get()
        if valid(jc) then
            pcall(function()
                jc.MaxJumps = 99
                jc.RemainingJumps = 99
                jc.bJumpDisabled = false
                jc:ResetRemainingJumps()
                T.jump_resets = T.jump_resets + 1
            end)
        end
    end)

    local okw = pcall(RegisterHook, "/Script/SM2.SM2PlayerCharacter:RefreshTotalMoveSpeed", function(self)
        if not S.speed then return end
        local pc = self:get()
        if valid(pc) and pc.CharacterMovement and valid(pc.CharacterMovement) then
            local cur = pc.CharacterMovement.MaxWalkSpeed
            if not T.walk_base and type(cur) == "number" and cur > 10 then T.walk_base = cur end
            if T.walk_base then
                T.walk_target = T.walk_base * speed_mult()
                pc.CharacterMovement.MaxWalkSpeed = T.walk_target
            end
        end
    end)

    T.hooks.jump_dec = okj
    T.hooks.move_refresh = okw
    log(string.format("Move hooks: jump=%s speed=%s", tostring(okj), tostring(okw)))
end

local function apply_jump_tick()
    local pc = player(); if not pc then return end
    local jc = pc.JumpComponent
    if valid(jc) then
        if S.jump then
            pcall(function()
                jc.bIsCheating = true
                jc.bUseMaxJump = false
                jc.bJumpDisabled = false
                jc.MaxJumps = 99
                jc.RemainingJumps = 99
            end)
        end
    end
    local dc = pc.DashComponent
    if valid(dc) and S.jump then
        pcall(function()
            dc.RemainingCooldownTime = 0.0
            dc.bTouchedGroundSinceLastDash = true
        end)
    end
end

local function jump_off()
    local pc = player(); if not pc then return end
    local jc = pc.JumpComponent
    if valid(jc) then
        pcall(function() jc.bIsCheating = false; jc.MaxJumps = 2; jc:ResetRemainingJumps() end)
    end
end

local function apply_speed()
    if not S.speed then return end
    local pc = player(); if not pc then return end
    local mv = pc.CharacterMovement; if not valid(mv) then return end
    local cur = mv.MaxWalkSpeed
    if type(cur) ~= "number" or cur <= 10 then return end
    if not T.walk_base then T.walk_base = cur end
    T.walk_target = T.walk_base * speed_mult()
    if math.abs(cur - T.walk_target) > 1.0 then
        mv.MaxWalkSpeed = T.walk_target
    end
end

local function speed_off()
    local pc = player()
    if pc and valid(pc.CharacterMovement) and T.walk_base then
        pcall(function() pc.CharacterMovement.MaxWalkSpeed = T.walk_base end)
        pcall(function() pc:ResetWalkSpeed() end)
    end
    T.walk_base, T.walk_target = nil, nil
end

---------------------------------------------------------------- Weapon & Utilities
local function weapon_tick()
    if not S.weapon then return end
    local pc = player(); if not pc then return end
    local sc = pc.ShootComponent
    if valid(sc) then
        pcall(function() sc:ForceOverheatValue(0.0, false) end)
        pcall(function() sc:EndOverheatLock() end)
    end
    local sg = pc.SignatureComponent
    if valid(sg) then
        local can = false
        pcall(function() can = sg:CanUseAbility() == true end)
        if not can then pcall(function() sg:AddChargeAmount(500.0) end) end
    end
end

local function full_heal()
    local pc = player(); if not pc then toast("No active player yet."); return false end
    local hc = pc.HealthComponent
    if valid(hc) then pcall(function() hc:SetCurrentHealthPercent(1.0) end) end
    local sc = pc.ShootComponent
    if valid(sc) then pcall(function() sc:ForceOverheatValue(0.0, false); sc:EndOverheatLock() end) end
    local sg = pc.SignatureComponent
    if valid(sg) then pcall(function() sg:AddChargeAmount(500.0) end) end
    toast("Party healed, weapon cooled, signature charged.")
    return true
end

local function kill_nearby()
    local pc = player(); if not pc then return false end
    local ctrl = controller(pc)
    local ppos = pc:K2_GetActorLocation()
    local r2 = CFG.kill_radius * CFG.kill_radius
    local killed = 0
    local enemies = FindAllOf("SM2EnemyBase")
    for _, e in ipairs(enemies or {}) do
        if valid(e) and not e:GetFullName():find("Default__", 1, true) then
            local okp, epos = pcall(function() return e:K2_GetActorLocation() end)
            if okp and epos then
                local dx, dy, dz = epos.X - ppos.X, epos.Y - ppos.Y, epos.Z - ppos.Z
                if dx * dx + dy * dy + dz * dz <= r2 then
                    local ehc = nil
                    pcall(function() ehc = e:GetHealthComponent() end)
                    if valid(ehc) then
                        local dead, inv = false, false
                        pcall(function() dead = ehc.bIsDead == true; inv = ehc:GetIsInvulnerable() == true end)
                        if not dead and not inv then
                            pcall(function() ehc:ApplyDamage(999999.0, pc, 0, true, false, 0) end)
                            killed = killed + 1
                        end
                    end
                end
            end
        end
    end
    toast(string.format("Damaged %d nearby enemies.", killed))
    return true
end

---------------------------------------------------------------- World Item ESP (F6)
local ESP_SPECS = {
    { cls = "SM2FloraMoula",      tag = "Flora",   kind = "flora",    check = function(a) local ok, r = pcall(function() return a:GetRemainingMoula() end); return (not ok) or (type(r) == "number" and r > 0) end },
    { cls = "SM2HardCurrency",    tag = "RareGem", kind = "flora" },
    { cls = "SM2SoftCurrency",    tag = "Crystal", kind = "currency" },
    { cls = "SM2Currency",        tag = "Orbs",    kind = "currency" },
    { cls = "SM2BigCrystal",      tag = "BigCrys", kind = "crystal",  check = function(a) local ok, h = pcall(function() return a.HealthComponent end); if ok and valid(h) then return h.bIsDead ~= true end; return true end },
    { cls = "SM2Crystal",         tag = "GreenSt", kind = "crystal",  check = function(a) local ok, h = pcall(function() return a.HealthComponent end); if ok and valid(h) then return h.bIsDead ~= true end; return true end },
    { cls = "SM2CristaHeart",     tag = "Heart",   kind = "crystal",  check = function(a) local ok, h = pcall(function() return a.HealthComponent end); if ok and valid(h) then return h.bIsDead ~= true end; return true end },
    { cls = "SM2ChallengePortal", tag = "Chal",    kind = "portal" },
    { cls = "SM2LevelPortal",     tag = "Exit",    kind = "portal" },
}

local function collect_esp_markers(scale)
    if not S.map then T.esp_count = 0; return {} end
    local pc = player(); local ctrl = controller(pc)
    if not (pc and ctrl) then T.esp_count = 0; return {} end
    local ppos = pc:K2_GetActorLocation()
    local cands = {}
    for _, sp in ipairs(ESP_SPECS) do
        local list = FindAllOf(sp.cls)
        if list then
            for _, a in ipairs(list) do
                if valid(a) and not a:GetFullName():find("Default__", 1, true) then
                    local ok_vis = true
                    if sp.check then ok_vis = sp.check(a) == true end
                    local hid = false
                    pcall(function() hid = a.bHidden == true end)
                    if ok_vis and not hid then
                        local okp, apos = pcall(function() return a:K2_GetActorLocation() end)
                        if okp and apos then
                            local dx, dy, dz = apos.X - ppos.X, apos.Y - ppos.Y, apos.Z - ppos.Z
                            local dist_m = math.sqrt(dx * dx + dy * dy + dz * dz) / 100.0
                            if dist_m <= CFG.esp_max_dist_m then
                                local scr = {}
                                local okproj, shown = pcall(function() return ctrl:ProjectWorldLocationToScreen(apos, scr, true) end)
                                if okproj and shown and scr.X and scr.Y and scr.X > -40 and scr.Y > -40 then
                                    cands[#cands + 1] = {
                                        dist = dist_m,
                                        x = scr.X / scale,
                                        y = scr.Y / scale,
                                        kind = sp.kind,
                                        text = string.format("%s [%dm]", sp.tag, math.floor(dist_m + 0.5)),
                                    }
                                end
                            end
                        end
                    end
                end
            end
        end
    end
    table.sort(cands, function(a, b) return a.dist < b.dist end)
    -- Suppress overlapping projected labels at roughly the same screen spot so clusters stay readable
    local kept = {}
    for _, m in ipairs(cands) do
        local clash = false
        for _, k in ipairs(kept) do
            if math.abs(m.x - k.x) < 115.0 and math.abs(m.y - k.y) < 22.0 then
                clash = true
                break
            end
        end
        if not clash then
            kept[#kept + 1] = m
            if #kept >= CFG.esp_max_items then break end
        end
    end
    T.esp_count = #cands
    return kept
end

---------------------------------------------------------------- HUD Model
local function active_count()
    local n = 0
    for _, k in ipairs({ "god", "rich", "jump", "speed", "map", "ohk", "weapon" }) do if S[k] then n = n + 1 end end
    return n
end

local function hud_model()
    local K = CFG.keys
    local function tog(id, key, label, on, text)
        return { id = id, key = key, label = label, on = on, text = text or (on and "ON" or "OFF"), tone = on and "on" or "off" }
    end
    local function act(id, key, label, text)
        return { id = id, key = key, label = label, on = false, text = text or "USE", tone = "action" }
    end

    local hpStr, curStr = "--/--", "-- / --"
    local pc = player()
    if pc then
        pcall(function()
            local hc = pc.HealthComponent
            if valid(hc) then hpStr = string.format("%d/%d", math.floor(hc:GetCurrentHealth() + 0.5), math.floor(hc:GetMaxHealth() + 0.5)) end
        end)
        local ps = pstate(pc)
        if valid(ps) then
            pcall(function() curStr = string.format("%d / %d", ps:GetSoftCurrencyValue(), ps:GetHardCurrencyValue()) end)
        end
    end

    local R = {
        god    = tog("god",    K.god,    "God Mode (Invincible)", S.god),
        ohk    = tog("ohk",    K.ohk,    "One-Hit Kill Enemies",  S.ohk),
        heal   = act("heal",   K.heal,   "Full Heal & Cool"),
        kill   = act("kill",   K.kill,   "Kill Nearby Enemies"),
        money  = act("money",  K.money,  "Add Crystals", "+" .. CFG.money_soft .. "/" .. CFG.money_hard),
        rich   = tog("rich",   K.rich,   "Unlimited Crystals & Flora", S.rich),
        weapon = tog("weapon", K.weapon, "No Overheat & Max Sig", S.weapon),
        jump   = tog("jump",   K.jump,   "Unlimited Jump & Air Dash", S.jump),
        speed  = tog("speed",  K.speed,  "Move Speed", S.speed, (S.speed and "ON" or "OFF") .. string.format(" x%.1f", speed_mult())),
        map    = tog("map",    K.map,    "Show All Items on Map (ESP)", S.map, S.map and ("ON (" .. T.esp_count .. ")") or "OFF"),
    }

    local footMsg = (os.clock() <= T.toast_until and T.last_toast) or string.format("HP %s  |  Crystals/Flora: %s", hpStr, curStr)
    local model = {
        title = "SMURFS 2 TRAINER v" .. VERSION,
        hint = "[" .. K.hud .. "] Hide",
        mini_title = "SMURFS 2 v" .. VERSION,
        active = active_count(),
        sections = {
            { name = "COMBAT & SURVIVAL", rows = { R.god, R.ohk, R.weapon, R.heal, R.kill } },
            { name = "MOVEMENT",          rows = { R.jump, R.speed } },
            { name = "RESOURCES & MAP",   rows = { R.money, R.rich, R.map } },
        },
        byid = R,
        footer_on = os.clock() <= T.toast_until,
        footer = footMsg,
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
            cfg = CFG.hud, esp_max = CFG.esp_max_items, valid = valid, log = log, pos = HUDPOS,
            on_click = function(id) local fn = ACTIONS[id]; if fn and ready() then pcall(fn) end end,
            on_collapse = function() S.hud = false end,
            on_expand = function() S.hud = true end,
            on_moved = function(x, y) local f = io.open(POS_FILE, "w"); if f then f:write(string.format("%.1f %.1f", x, y)); f:close() end end,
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
        if not ready() then return end
        -- Show trainer overlay cleanly even when pc isn't spawned yet (title screen), or only in level
        HUD.refresh(hud_model(), S.hud)
        local st = HUD.state()
        if st and valid(st.widget) then st.widget:SetVisibility(3) end
        local ctrl = pc and controller(pc) or nil
        if ctrl and S.map and HUD.esp then
            local sc = HUD.viewport_scale()
            HUD.esp(collect_esp_markers(sc))
        elseif HUD.esp then
            HUD.esp({})
        end
        if ctrl and HUD.mouse then
            local curShown = false
            pcall(function() curShown = ctrl.bShowMouseCursor == true end)
            HUD.mouse(ctrl, curShown)
        end
    end)
    if not ok then
        HUD_ERR = HUD_ERR + 1
        if HUD_ERR <= 5 then log("HUD error: " .. tostring(e)) end
    end
end

---------------------------------------------------------------- Actions & Keybinds
local function toggle(name)
    S[name] = not S[name]
    log(name .. " -> " .. tostring(S[name]))
    if name == "god" then
        apply_god_state()
        toast("God Mode: " .. (S.god and "ON" or "OFF"))
    elseif name == "speed" then
        if S.speed then apply_speed() else speed_off() end
        toast("Move Speed: " .. (S.speed and string.format("%.1fx", speed_mult()) or "1.0x (OFF)"))
    elseif name == "jump" then
        if S.jump then apply_jump_tick() else jump_off() end
        toast("Unlimited Jump & Air Dash: " .. (S.jump and "ON" or "OFF"))
    elseif name == "rich" then
        if S.rich then rich_tick() end
        toast("Unlimited Crystals & Flora: " .. (S.rich and "ON" or "OFF"))
    elseif name == "map" then
        toast("World Item ESP: " .. (S.map and "ON" or "OFF"))
    elseif name == "ohk" then
        toast("One-Hit Kill: " .. (S.ohk and "ON" or "OFF"))
    elseif name == "weapon" then
        if S.weapon then weapon_tick() end
        toast("No Overheat & Max Signature: " .. (S.weapon and "ON" or "OFF"))
    end
    hud_refresh()
end

local function cycle_speed()
    if not S.speed then
        S.speed = true; S.speed_idx = 1; apply_speed()
    else
        S.speed_idx = S.speed_idx + 1
        if S.speed_idx > #CFG.speed_steps then S.speed = false; S.speed_idx = 1; speed_off() else apply_speed() end
    end
    toast("Move Speed: " .. (S.speed and string.format("%.1fx", speed_mult()) or "1.0x (OFF)"))
    hud_refresh()
end

ACTIONS.god    = function() toggle("god") end
ACTIONS.ohk    = function() toggle("ohk") end
ACTIONS.weapon = function() toggle("weapon") end
ACTIONS.heal   = function() full_heal(); hud_refresh() end
ACTIONS.kill   = function() kill_nearby(); hud_refresh() end
ACTIONS.money  = function() add_money(); hud_refresh() end
ACTIONS.rich   = function() toggle("rich") end
ACTIONS.jump   = function() toggle("jump") end
ACTIONS.speed  = cycle_speed
ACTIONS.map    = function() toggle("map") end
ACTIONS.hud    = function() S.hud = not S.hud; hud_refresh() end
_G.SM2_TRAINER.ACTIONS = ACTIONS

local function bind(action, keyname, fn)
    local key = Key[keyname]
    if not key then log("unknown key for " .. action .. ": " .. tostring(keyname)); return end
    RegisterKeyBind(key, function()
        ExecuteInGameThread(function()
            if not ready() then return end
            local ok, e = pcall(fn)
            if not ok then log(action .. " error: " .. tostring(e)) end
        end)
    end)
end

for _, a in ipairs({ "god", "money", "rich", "jump", "speed", "map", "ohk", "weapon", "heal", "kill", "hud" }) do
    bind(a, CFG.keys[a], ACTIONS[a])
end
if Key.INS then bind("hud_ins", "INS", ACTIONS.hud) end

install_combat_hooks()
install_movement_hooks()

local tick = 0
LoopAsync(250, function()
    tick = tick + 1
    ExecuteInGameThread(function()
        if not ready() then return end
        local pc = player()
        if pc then
            if S.god and tick % 2 == 0 then pcall(apply_god_state) end
            if S.jump then pcall(apply_jump_tick) end
            if S.speed then pcall(apply_speed) end
            if S.weapon then pcall(weapon_tick) end
            if S.rich and tick % 4 == 0 then pcall(rich_tick) end
        end
        if S.map or tick % 2 == 0 then
            hud_refresh()
        end
    end)
    return false
end)

-- Optional dev/selftest hook
do
    local f = io.open(DIR .. "dev.lua", "r")
    if f then f:close(); local ok, e = pcall(dofile, DIR .. "dev.lua"); if not ok then log("dev.lua failed: " .. tostring(e)) end end
end

log("SM2_Trainer " .. VERSION .. " loaded. [" .. CFG.keys.hud .. "/Insert] toggles menu.")
