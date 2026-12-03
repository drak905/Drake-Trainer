-- MOTD_Trainer settings. Edit and restart the game. Keys use the UE4SS key names (F1..F12, J, PAGE_UP, ...).
-- Avoid keys the game uses: A D E F M Q R S W, Space, Tab, Esc, Shift, Ctrl, 1-4, mouse buttons.
return {
    keys = {
        god = "F1", money = "F2", rich = "F3", jump = "F4", speed = "F5", map = "F6",
        sp = "F7", heal = "F8", unlock = "F9", kill = "F10", hud = "F11",
        jump_press = "J",          -- the key that makes the jump while "Unlimited Jump" is ON
    },
    money_big = 5000,              -- F2: gold added per press
    money_floor = 99999,           -- F3: gold is topped up to this value whenever it drops below it
    item_floor = 99,               -- F3: abyssal ores / ingots, weapon parts / chunks are topped up to this value
    speed_mult = 2.0,              -- F5: walk speed multiplier
    jump_force = 1300.0,           -- J: upward launch speed of the jump (about 300 units of height)
    kill_radius = 2500.0,          -- F10: radius for "Kill Nearby Enemies"
    startup_delay = 8.0,           -- seconds after the game starts before the trainer reacts
    show_hud = true,
    hud_x = 20.0, hud_y = 190.0,
    hud = { width = 440.0 },
}
