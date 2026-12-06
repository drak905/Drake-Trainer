-- SM2_Trainer configuration
return {
    keys = {
        god     = "F1",
        money   = "F2",
        rich    = "F3",
        jump    = "F4",
        speed   = "F5",
        map     = "F6",
        ohk     = "F7",
        weapon  = "F8",
        heal    = "F9",
        kill    = "F10",
        hud     = "F11",
    },
    defaults = {
        god     = false,
        rich    = false,
        jump    = false,
        speed   = false,
        map     = false,
        ohk     = false,
        weapon  = false,
    },
    money_soft      = 10000,   -- F2: +10,000 Green Crystals (SoftCurrency)
    money_hard      = 50,      -- F2: +50 Flora Moula (HardCurrency)
    soft_floor      = 99999,   -- F3: minimum SoftCurrency kept
    hard_floor      = 999,     -- F3: minimum HardCurrency kept
    speed_steps     = { 2.0, 3.0, 1.5 },
    kill_radius     = 3500.0,  -- F10 radius in uu (35m)
    esp_max_dist_m  = 180.0,   -- F6 max distance in meters
    esp_max_items   = 24,
    startup_delay   = 6.0,     -- seconds after UE4SS init before active loops
    hud_x           = 1500.0,
    hud_y           = 300.0,
    show_hud        = true,
    hud             = { width = 396.0 },
}
