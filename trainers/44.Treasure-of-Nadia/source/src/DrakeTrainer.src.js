//=============================================================================
// DrakeTrainer.js
//=============================================================================
/*:
 * @plugindesc Drake Trainer v1.0.0 - in-game trainer menu with F-key toggles (money, items, speed, pickup markers, no-clip).
 * @author Drake
 *
 * @help
 * Treasure of Nadia Trainer. Keys are set in DrakeTrainer.ini (same folder as this file).
 * Press F1 in the game for the menu. Remove the plugin line from plugins.js (Uninstall.bat does it) to turn it off.
 * Plain ES2015 on purpose: the game runs on NW.js 0.29 (Chromium 65).
 * The trainer never writes a switch. It writes variable 2 (money) and the money text variable 51
 * (the same text CE027 builds), item counts of items the party already owns, and nothing else.
 * It makes no network calls.
 */
(function () {
    'use strict';

    var VERSION = '1.0.0';
    var NAME = 'DrakeTrainer';

    // ------------------------------------------------------------------ files, ini, log
    var fs = null, path = null;
    try { if (typeof require === 'function') { fs = require('fs'); path = require('path'); } } catch (e) { fs = null; }

    function pluginDir() {
        // In NW.js the page URL is chrome-extension://<id>/www/..., not file://, so the folder comes from Game.exe's folder.
        var cands = [];
        try { if (path) { cands.push(path.dirname(process.execPath)); } } catch (e) { }
        try { cands.push(process.cwd()); } catch (e1) { }
        for (var i = 0; i < cands.length; i++) {
            var d = String(cands[i]).replace(/\\/g, '/').replace(/\/$/, '') + '/www/js/plugins/';
            try { if (fs && fs.existsSync(d + 'DrakeTrainer.js')) { return d; } } catch (e2) { }
        }
        try {
            var src = document.currentScript && document.currentScript.src;
            if (src && /^file:\/\/\//.test(src)) { return decodeURIComponent(src.replace(/^file:\/\/\//, '').replace(/[?#].*$/, '')).replace(/\/[^\/]*$/, '/'); }
        } catch (e3) { }
        return cands.length ? String(cands[0]).replace(/\\/g, '/') + '/www/js/plugins/' : '';
    }
    var DIR = pluginDir();
    var INI_PATH = DIR + 'DrakeTrainer.ini';
    var LOG_PATH = DIR + 'DrakeTrainer.log';

    var logLines = 0;
    function log(msg) {
        try {
            if (!fs || !CFG.LogToFile || logLines > 400) { return; }
            logLines++;
            fs.appendFileSync(LOG_PATH, new Date().toISOString().substr(11, 12) + ' ' + msg + '\n');
        } catch (e) { }
    }

    var CFG = {
        KeyMenu: 'F1', KeyAddMoney: 'F6', KeyUnlimitedMoney: 'F7', KeyUnlimitedItems: 'F8', KeySpeed: 'F9',
        KeyMarkers: 'F10', KeyNoClip: 'F11', KeyLanguage: 'F12',
        MoneyStep: 10000, MoneyFloor: 9999999, MoneyCap: 99999999, ItemTarget: 99, ItemsIncludeKeyItems: 0,
        Language: 'auto', LogToFile: 1
    };
    var iniText = '';
    function readIni() {
        try {
            if (!fs || !fs.existsSync(INI_PATH)) { return; }
            iniText = fs.readFileSync(INI_PATH, 'utf8');
            iniText.split(/\r?\n/).forEach(function (line) {
                var t = line.replace(/^\s+|\s+$/g, '');
                if (!t || t.charAt(0) === ';' || t.charAt(0) === '#') { return; }
                var k = t.indexOf('=');
                if (k < 1) { return; }
                var name = t.substr(0, k).replace(/\s+$/, ''), val = t.substr(k + 1).replace(/^\s+|\s+$/g, '');
                if (!CFG.hasOwnProperty(name)) { return; }
                if (typeof CFG[name] === 'number') { var n = Number(val); if (isFinite(n)) { CFG[name] = n; } } else { CFG[name] = val; }
            });
        } catch (e) { }
    }
    function writeIniValue(name, value) {
        try {
            if (!fs || !fs.existsSync(INI_PATH)) { return; }
            var txt = fs.readFileSync(INI_PATH, 'utf8');
            var re = new RegExp('^' + name + '\\s*=.*$', 'm');
            txt = re.test(txt) ? txt.replace(re, name + '=' + value) : txt.replace(/\s*$/, '\n') + name + '=' + value + '\n';
            fs.writeFileSync(INI_PATH, txt);
        } catch (e) { }
    }
    readIni();
    if (CFG.LogToFile && fs) { try { fs.writeFileSync(LOG_PATH, ''); } catch (e) { } }

    // ------------------------------------------------------------------ keys
    function keyCode(name) {
        var n = String(name || '').replace(/\s+/g, '').toUpperCase();
        if (!n || n === 'NONE' || n === 'OFF') { return 0; }
        var m = /^F(\d{1,2})$/.exec(n);
        if (m) { var f = Number(m[1]); return (f >= 1 && f <= 24) ? 111 + f : 0; }
        if (/^[A-Z]$/.test(n)) { return n.charCodeAt(0); }
        if (/^[0-9]$/.test(n)) { return n.charCodeAt(0); }
        return 0;
    }
    var ACTIONS = ['menu', 'addMoney', 'unlimitedMoney', 'unlimitedItems', 'speed', 'markers', 'noclip', 'language'];
    var CFGKEY = { menu: 'KeyMenu', addMoney: 'KeyAddMoney', unlimitedMoney: 'KeyUnlimitedMoney', unlimitedItems: 'KeyUnlimitedItems', speed: 'KeySpeed', markers: 'KeyMarkers', noclip: 'KeyNoClip', language: 'KeyLanguage' };
    var KEYS = {};      // action -> keyCode
    var KEYNAME = {};   // action -> label
    ACTIONS.forEach(function (a) {
        var raw = CFG[CFGKEY[a]];
        KEYS[a] = keyCode(raw);
        KEYNAME[a] = KEYS[a] ? String(raw).replace(/\s+/g, '').toUpperCase() : '-';
    });
    // F2 to F5 belong to the game (F5 reloads it). Keep the mapping, but say so in the log.
    ACTIONS.forEach(function (a) { if (KEYS[a] >= 113 && KEYS[a] <= 116) { log('warning: ' + CFGKEY[a] + '=' + KEYNAME[a] + ' is a game key (F2 FPS, F3 stretch, F4 fullscreen, F5 reload)'); } });

    // ------------------------------------------------------------------ text
    var T = {
        en: {
            title: 'Drake Trainer', menuHint: 'menu', on: 'ON', off: 'OFF',
            addMoney: 'Add money', unlimitedMoney: 'Unlimited money', unlimitedItems: 'Unlimited items (owned items to %1)',
            speed: 'Move speed x2', markers: 'Show pickups on the map', noclip: 'No-clip: walk through walls',
            language: 'Language: English',
            money: 'Money', pickups: 'Pickups on this map', notMap: 'Open a map to use this.',
            noteGod: 'God mode and jump: this game has no HP, fights or jumping. No-clip replaces both.',
            noteTrainer: 'Trainer is on. Save files keep the changes.',
            toastMoney: 'Money +%1', toastMoneyCap: 'Money is at the maximum', toastOn: '%1: ON', toastOff: '%1: OFF',
            toastMoved: 'Moved to the nearest free tile', toastStart: 'Drake Trainer ready. Press %1 for the menu.',
            short: { unlimitedMoney: 'Money', unlimitedItems: 'Items', speed: 'Speed x2', markers: 'Pickups', noclip: 'No-clip' },
            name: { unlimitedMoney: 'Unlimited money', unlimitedItems: 'Unlimited items', speed: 'Move speed x2', markers: 'Pickup markers', noclip: 'No-clip' },
            active: 'Active'
        },
        vi: {
            title: 'Drake Trainer', menuHint: 'menu', on: 'B\u1eacT', off: 'T\u1eaeT',
            addMoney: 'Th\u00eam ti\u1ec1n', unlimitedMoney: 'Ti\u1ec1n kh\u00f4ng gi\u1edbi h\u1ea1n', unlimitedItems: 'V\u1eadt ph\u1ea9m kh\u00f4ng gi\u1edbi h\u1ea1n (v\u1eadt ph\u1ea9m \u0111ang c\u00f3 l\u00ean %1)',
            speed: 'T\u1ed1c \u0111\u1ed9 di chuy\u1ec3n x2', markers: 'Hi\u1ec7n v\u1eadt ph\u1ea9m tr\u00ean b\u1ea3n \u0111\u1ed3', noclip: 'Xuy\u00ean t\u01b0\u1eddng (kh\u00f4ng va ch\u1ea1m)',
            language: 'Ng\u00f4n ng\u1eef: Ti\u1ebfng Vi\u1ec7t',
            money: 'Ti\u1ec1n', pickups: 'V\u1eadt ph\u1ea9m tr\u00ean b\u1ea3n \u0111\u1ed3 n\u00e0y', notMap: 'H\u00e3y m\u1edf m\u1ed9t b\u1ea3n \u0111\u1ed3 \u0111\u1ec3 d\u00f9ng.',
            noteGod: 'B\u1ea5t t\u1eed v\u00e0 nh\u1ea3y: game n\u00e0y kh\u00f4ng c\u00f3 m\u00e1u, chi\u1ebfn \u0111\u1ea5u hay nh\u1ea3y. Xuy\u00ean t\u01b0\u1eddng thay cho c\u1ea3 hai.',
            noteTrainer: 'Trainer \u0111ang b\u1eadt. File l\u01b0u s\u1ebd gi\u1eef c\u00e1c thay \u0111\u1ed5i.',
            toastMoney: 'Ti\u1ec1n +%1', toastMoneyCap: 'Ti\u1ec1n \u0111\u00e3 \u0111\u1ea1t t\u1ed1i \u0111a', toastOn: '%1: B\u1eacT', toastOff: '%1: T\u1eaeT',
            toastMoved: '\u0110\u00e3 chuy\u1ec3n \u0111\u1ebfn \u00f4 tr\u1ed1ng g\u1ea7n nh\u1ea5t', toastStart: 'Drake Trainer \u0111\u00e3 s\u1eb5n s\u00e0ng. B\u1ea5m %1 \u0111\u1ec3 m\u1edf menu.',
            short: { unlimitedMoney: 'Ti\u1ec1n', unlimitedItems: 'V\u1eadt ph\u1ea9m', speed: 'T\u1ed1c \u0111\u1ed9 x2', markers: 'Hi\u1ec7n v\u1eadt ph\u1ea9m', noclip: 'Xuy\u00ean t\u01b0\u1eddng' },
            name: { unlimitedMoney: 'Ti\u1ec1n kh\u00f4ng gi\u1edbi h\u1ea1n', unlimitedItems: 'V\u1eadt ph\u1ea9m kh\u00f4ng gi\u1edbi h\u1ea1n', speed: 'T\u1ed1c \u0111\u1ed9 x2', markers: 'Hi\u1ec7n v\u1eadt ph\u1ea9m', noclip: 'Xuy\u00ean t\u01b0\u1eddng' },
            active: '\u0110ang b\u1eadt'
        }
    };
    var lang = 'en';
    function chooseLang() {
        var l = String(CFG.Language || 'auto').toLowerCase();
        if (l === 'vi' || l === 'en') { lang = l; return; }
        try { lang = /^vi/i.test(navigator.language || '') ? 'vi' : 'en'; } catch (e) { lang = 'en'; }
    }
    chooseLang();
    function tr() { return T[lang]; }
    function fmt(s) { for (var i = 1; i < arguments.length; i++) { s = s.replace('%' + i, arguments[i]); } return s; }
    function num(n) { return String(n).replace(/\B(?=(\d{3})+(?!\d))/g, lang === 'vi' ? '.' : ','); }

    // ------------------------------------------------------------------ state
    var S = { menu: false, unlimitedMoney: false, unlimitedItems: false, speed: false, markers: false, noclip: false, hud: true };
    var tickCount = 0;
    var lastSafe = null;      // { map, x, y } last free tile seen while the hero was walking normally
    var pickupCount = 0;
    var pickupEvents = [];

    function inMap() { try { return !!(window.$gamePlayer && window.$gameMap && window.$gameVariables && SceneManager._scene instanceof Scene_Map); } catch (e) { return false; } }
    // The title screen has game objects too (the pre-title events use a map), but no game is running there: touch nothing.
    function hasGame() { return !!(window.$gamePlayer && window.$gameMap && window.$gameVariables && window.$gameParty && $gameMap.mapId() > 0 && !(SceneManager._scene instanceof Scene_Title) && !(SceneManager._scene instanceof Scene_Boot)); }

    // ------------------------------------------------------------------ money
    function setMoneyText() {
        // same text the game's own common event 27 ("Add Comma to Money") builds
        var commas = String($gameVariables.value(2)).replace(/\B(?=(\d{3})+(?!\d))/g, ',');
        $gameVariables.setValue(51, commas);
        $gameVariables.setValue(51, '$' + $gameVariables.value(51));
    }
    function setMoney(v) { $gameVariables.setValue(2, v); setMoneyText(); }
    function moneyNow() { var v = Number($gameVariables.value(2)); return isFinite(v) ? v : 0; }
    function addMoney() {
        if (!hasGame()) { toast(tr().notMap); return; }
        var cap = CFG.MoneyCap, v = moneyNow();
        if (v >= cap) { toast(tr().toastMoneyCap); return; }
        var nv = Math.min(cap, v + CFG.MoneyStep);
        setMoney(nv);
        toast(fmt(tr().toastMoney, num(nv - v)));
        log('addMoney ' + v + ' -> ' + nv);
    }
    function keepMoney() {
        if (!S.unlimitedMoney || !hasGame()) { return; }
        var floor = Math.min(CFG.MoneyFloor, CFG.MoneyCap);
        if (moneyNow() < floor) { setMoney(floor); }
    }

    // ------------------------------------------------------------------ items
    function keepItems() {
        if (!S.unlimitedItems || !hasGame()) { return; }
        var list = $gameParty.items(), changed = 0;
        for (var i = 0; i < list.length; i++) {
            var it = list[i];
            if (!it || !it.name) { continue; }
            if (it.itypeId !== 1 && !(CFG.ItemsIncludeKeyItems && (it.itypeId === 2 || it.itypeId === 3))) { continue; }
            var want = Math.min(CFG.ItemTarget, $gameParty.maxItems(it)), n = $gameParty.numItems(it);
            if (n > 0 && n < want) { $gameParty.gainItem(it, want - n); changed++; }
        }
        if (changed) { log('items topped up: ' + changed); }
    }

    // ------------------------------------------------------------------ speed (player only, not during events)
    var origRealMoveSpeed = Game_CharacterBase.prototype.realMoveSpeed;
    Game_CharacterBase.prototype.realMoveSpeed = function () {
        var s = origRealMoveSpeed.call(this);
        if (S.speed && this === $gamePlayer && !$gameMap.isEventRunning()) { s += 1; }
        return s;
    };

    // ------------------------------------------------------------------ no-clip
    var origDebugThrough = Game_Player.prototype.isDebugThrough;
    Game_Player.prototype.isDebugThrough = function () { return S.noclip || origDebugThrough.call(this); };

    function tileOk(x, y) {
        // Same test the game uses: at least one direction out of the tile, and no solid event on it.
        if (!$gameMap.isValid(x, y)) { return false; }
        var out = false, ds = [2, 4, 6, 8];
        for (var i = 0; i < ds.length; i++) { if ($gamePlayer.isMapPassable(x, y, ds[i])) { out = true; break; } }
        if (!out) { return false; }
        var ev = $gameMap.eventsXyNt(x, y);
        for (var j = 0; j < ev.length; j++) { if (ev[j].isNormalPriority()) { return false; } }
        return true;
    }
    function rememberSafe() {
        if (!hasGame() || $gamePlayer.isMoving() || $gamePlayer.isTransferring()) { return; }
        if (tileOk($gamePlayer.x, $gamePlayer.y)) { lastSafe = { map: $gameMap.mapId(), x: $gamePlayer.x, y: $gamePlayer.y }; }
    }
    function leaveWall() {
        if (!hasGame()) { return; }
        var px = $gamePlayer.x, py = $gamePlayer.y;
        if (tileOk(px, py)) { return; }
        var best = null, bd = 1e9;
        for (var r = 1; r <= 24 && !best; r++) {
            for (var dx = -r; dx <= r; dx++) {
                for (var dy = -r; dy <= r; dy++) {
                    if (Math.max(Math.abs(dx), Math.abs(dy)) !== r) { continue; }
                    var d = dx * dx + dy * dy, x = px + dx, y = py + dy;
                    if (d < bd && tileOk(x, y)) { bd = d; best = { x: x, y: y }; }
                }
            }
        }
        if (!best && lastSafe && lastSafe.map === $gameMap.mapId()) { best = lastSafe; }
        if (best) {
            $gamePlayer.locate(best.x, best.y);
            toast(tr().toastMoved);
            log('noclip off: hero was blocked at ' + px + ',' + py + ', moved to ' + best.x + ',' + best.y);
        } else { log('noclip off: hero blocked at ' + px + ',' + py + ' and no free tile found within 24'); }
    }

    // ------------------------------------------------------------------ pickups (events that give an item, still active on this map)
    var listCache = (typeof WeakMap === 'function') ? new WeakMap() : null;
    function listGives(list, depth) {
        // shortcut: follows common events two levels deep; items given only from a script or a deeper chain are missed.
        if (!list || !list.length) { return false; }
        if (listCache) { var c = listCache.get(list); if (c !== undefined) { return c; } }
        var r = false;
        for (var i = 0; i < list.length && !r; i++) {
            var cmd = list[i], code = cmd.code;
            if (code === 126 && cmd.parameters[1] === 0) { r = true; }
            else if ((code === 355 || code === 655) && /gainItem\s*\(/.test(String(cmd.parameters[0]))) { r = true; }
            else if (code === 117 && depth < 2) { var ce = window.$dataCommonEvents && $dataCommonEvents[cmd.parameters[0]]; if (ce && listGives(ce.list, depth + 1)) { r = true; } }
        }
        if (listCache) { listCache.set(list, r); }
        return r;
    }
    function scanPickups() {
        var out = [];
        if (!hasGame()) { pickupEvents = out; pickupCount = 0; return; }
        var evs = $gameMap.events();
        for (var i = 0; i < evs.length; i++) {
            var e = evs[i];
            if (!e || e._erased || e._pageIndex < 0 || e._trigger > 2) { continue; }
            if (listGives(e.list(), 0)) { out.push(e); }
        }
        pickupEvents = out; pickupCount = out.length;
    }

    // ------------------------------------------------------------------ overlay (HTML, pointer-events none)
    var root, panel, hud, toasts, layer, markerDivs = [], toastTimers = [];
    var FONT = '"Segoe UI", Tahoma, Arial, sans-serif';
    function el(tag, css, parent) { var d = document.createElement(tag); d.style.cssText = css || ''; if (parent) { parent.appendChild(d); } return d; }
    function buildOverlay() {
        // Graphics.initialize() (Scene_Boot) zeroes every z-index that exists at that time, so build only after the canvas exists.
        if (root || !document.body || !(window.Graphics && Graphics._canvas)) { return; }
        root = el('div', 'position:fixed;left:0;top:0;width:100%;height:100%;pointer-events:none;z-index:9999;overflow:hidden;font-family:' + FONT + ';-webkit-user-select:none;user-select:none;', document.body);
        root.id = 'drake-trainer';
        layer = el('div', 'position:absolute;left:0;top:0;width:100%;height:100%;pointer-events:none;', root);
        hud = el('div', 'position:absolute;left:8px;top:6px;padding:3px 9px;border-radius:4px;background:rgba(0,0,0,.62);color:#9fe870;font-size:13px;line-height:18px;display:none;white-space:nowrap;text-shadow:0 1px 1px #000;', root);
        panel = el('div', 'position:absolute;left:12px;top:34px;min-width:370px;max-width:560px;padding:10px 14px;border-radius:8px;background:rgba(10,12,20,.88);border:1px solid rgba(159,232,112,.55);color:#e8ecf2;font-size:15px;line-height:23px;display:none;box-shadow:0 4px 18px rgba(0,0,0,.6);', root);
        toasts = el('div', 'position:absolute;left:12px;bottom:12px;pointer-events:none;', root);
    }
    function toast(msg) {
        buildOverlay();
        if (!toasts) { return; }
        var d = el('div', 'margin-top:4px;padding:4px 11px;border-radius:5px;background:rgba(0,0,0,.78);color:#fff;font-size:15px;line-height:21px;border-left:4px solid #9fe870;', toasts);
        d.textContent = msg;
        while (toasts.childNodes.length > 4) { toasts.removeChild(toasts.firstChild); }
        setTimeout(function () { if (d.parentNode) { d.parentNode.removeChild(d); } }, 2300);
    }
    function onOff(b) { return b ? '<span style="color:#9fe870;font-weight:700">' + tr().on + '</span>' : '<span style="color:#ff8d8d">' + tr().off + '</span>'; }
    function esc(s) { return String(s).replace(/&/g, '&amp;').replace(/</g, '&lt;'); }
    function row(key, label, state) {
        return '<div style="display:flex;justify-content:space-between;gap:18px"><span><b style="display:inline-block;min-width:34px;color:#ffd866">' + esc(key) + '</b> ' + esc(label) + '</span><span>' + (state === undefined ? '' : state) + '</span></div>';
    }
    function renderPanel() {
        if (!panel) { return; }
        if (!S.menu) { panel.style.display = 'none'; return; }
        var t = tr(), h = '<div style="font-weight:700;color:#9fe870;font-size:17px;margin-bottom:4px">' + esc(t.title) + ' v' + VERSION + ' <span style="font-weight:400;color:#9aa4b2;font-size:13px">(' + esc(KEYNAME.menu) + ' ' + esc(t.menuHint) + ')</span></div>';
        var m = '';
        if (hasGame()) { m = num(moneyNow()); }
        h += row(KEYNAME.addMoney, t.addMoney + ' +' + num(CFG.MoneyStep), '<span style="color:#9aa4b2">' + esc(t.money) + ': ' + esc(m || '-') + '</span>');
        h += row(KEYNAME.unlimitedMoney, t.unlimitedMoney + ' (' + num(CFG.MoneyFloor) + ')', onOff(S.unlimitedMoney));
        h += row(KEYNAME.unlimitedItems, fmt(t.unlimitedItems, CFG.ItemTarget), onOff(S.unlimitedItems));
        h += row(KEYNAME.speed, t.speed, onOff(S.speed));
        h += row(KEYNAME.markers, t.markers, onOff(S.markers) + (S.markers ? ' <span style="color:#9aa4b2">(' + pickupCount + ')</span>' : ''));
        h += row(KEYNAME.noclip, t.noclip, onOff(S.noclip));
        h += row(KEYNAME.language, t.language);
        h += '<div style="margin-top:6px;font-size:13px;line-height:18px;color:#9aa4b2">' + esc(t.noteGod) + '<br>' + esc(t.noteTrainer) + '</div>';
        panel.innerHTML = h;
        panel.style.display = 'block';
    }
    function renderHud() {
        if (!hud) { return; }
        var t = tr(), names = [];
        ['unlimitedMoney', 'unlimitedItems', 'speed', 'markers', 'noclip'].forEach(function (k) { if (S[k]) { names.push(t.short[k]); } });
        if (!names.length) { hud.style.display = 'none'; return; }
        hud.textContent = t.title + ' | ' + t.active + ': ' + names.join(', ');
        hud.style.display = 'block';
    }
    function refreshUi() { buildOverlay(); renderPanel(); renderHud(); }

    function getMarker(i) {
        if (markerDivs[i]) { return markerDivs[i]; }
        var d = el('div', 'position:absolute;left:0;top:0;width:26px;height:26px;margin:-13px 0 0 -13px;border-radius:50%;background:#ffd866;border:3px solid #1b1b1b;box-sizing:border-box;color:#1b1b1b;font:700 15px/20px ' + FONT + ';text-align:center;box-shadow:0 0 6px 2px rgba(255,216,102,.85);display:none;will-change:transform;', layer);
        d.textContent = '!';
        markerDivs[i] = d;
        return d;
    }
    function updateMarkers() {
        if (!layer) { return; }
        var show = S.markers && inMap() && !$gameMap.isEventRunning() ? pickupEvents : [];
        var cv = window.Graphics && Graphics._canvas, n = 0;
        if (show.length && cv) {
            var rect = cv.getBoundingClientRect(), gw = Graphics.width || rect.width, gh = Graphics.height || rect.height;
            var kx = rect.width / gw, ky = rect.height / gh, tw = $gameMap.tileWidth(), th = $gameMap.tileHeight();
            var zs = $gameScreen.zoomScale(), zx = $gameScreen.zoomX(), zy = $gameScreen.zoomY();
            for (var i = 0; i < show.length; i++) {
                var e = show[i];
                var sx = ($gameMap.adjustX(e._realX) + 0.5) * tw, sy = ($gameMap.adjustY(e._realY) + 0.5) * th - 6;
                if (zs !== 1) { sx = sx * zs - zx * (zs - 1); sy = sy * zs - zy * (zs - 1); }
                var px = rect.left + sx * kx, py = rect.top + sy * ky;
                if (px < rect.left - 20 || px > rect.right + 20 || py < rect.top - 20 || py > rect.bottom + 20) { continue; }
                var d = getMarker(n++);
                d.style.display = 'block';
                d.style.transform = 'translate(' + Math.round(px) + 'px,' + Math.round(py) + 'px)';
            }
        }
        for (var j = n; j < markerDivs.length; j++) { if (markerDivs[j].style.display !== 'none') { markerDivs[j].style.display = 'none'; } }
    }

    // ------------------------------------------------------------------ toggles and keys
    function toggle(name) {
        if (name === 'noclip' || name === 'speed' || name === 'unlimitedMoney' || name === 'unlimitedItems' || name === 'markers') {
            S[name] = !S[name];
            if (name === 'noclip' && !S.noclip) { leaveWall(); }
            if (name === 'noclip' && S.noclip) { rememberSafe(); }
            if (name === 'markers' && S.markers) { scanPickups(); }
            if (name === 'unlimitedMoney' && S.unlimitedMoney) { keepMoney(); }
            if (name === 'unlimitedItems' && S.unlimitedItems) { keepItems(); }
            toast(fmt(S[name] ? tr().toastOn : tr().toastOff, tr().name[name]));
            log('toggle ' + name + ' = ' + S[name]);
            refreshUi();
        }
    }
    function toggleLang() {
        lang = (lang === 'vi') ? 'en' : 'vi';
        writeIniValue('Language', lang);
        log('language = ' + lang);
        refreshUi();
        toast(tr().language);
    }
    function onKey(ev) {
        try {
            if (ev.repeat || ev.ctrlKey || ev.altKey || ev.shiftKey || ev.metaKey) { return; }
            var k = ev.keyCode, act = null;
            for (var i = 0; i < ACTIONS.length; i++) { if (KEYS[ACTIONS[i]] && KEYS[ACTIONS[i]] === k) { act = ACTIONS[i]; break; } }
            if (!act) { return; }
            log('key ' + KEYNAME[act] + ' -> ' + act);
            ev.preventDefault();
            if (act === 'menu') { S.menu = !S.menu; if (S.menu) { scanPickups(); } refreshUi(); }
            else if (act === 'addMoney') { addMoney(); refreshUi(); }
            else if (act === 'language') { toggleLang(); }
            else { toggle(act); }
        } catch (e) { log('onKey error: ' + (e && e.stack || e)); }
    }
    window.addEventListener('keydown', onKey, true);

    // ------------------------------------------------------------------ per-frame tick (after the scene update)
    function tick() {
        tickCount++;
        if (!root) { buildOverlay(); if (root) { refreshUi(); toast(fmt(tr().toastStart, KEYNAME.menu)); } }
        if (!hasGame()) { return; }
        if (S.unlimitedMoney) { keepMoney(); }
        if (S.unlimitedItems && tickCount % 20 === 0) { keepItems(); }
        if (!S.noclip && tickCount % 10 === 0) { rememberSafe(); }
        if ((S.markers || S.menu) && tickCount % 15 === 0) { scanPickups(); if (S.menu) { renderPanel(); } }
        if (S.markers || markerDivs.length) { updateMarkers(); }
    }
    var origUpdateScene = SceneManager.updateScene;
    SceneManager.updateScene = function () {
        origUpdateScene.call(this);
        try { tick(); } catch (e) { if (!tick.failed) { tick.failed = true; log('tick error: ' + (e && e.stack || e)); } }
    };

    // ------------------------------------------------------------------ start
    function start() {
        log(NAME + ' ' + VERSION + ' loaded. keys: ' + ACTIONS.map(function (a) { return a + '=' + KEYNAME[a]; }).join(' ') + ' lang=' + lang + ' dir=' + DIR);
    }
    if (document.body) { start(); } else { window.addEventListener('DOMContentLoaded', start); }
    window.DrakeTrainer = { version: VERSION, state: S, toggle: toggle, stats: function () { scanPickups(); return { pickups: pickupEvents.map(function (e) { return [e.eventId(), e.x, e.y]; }), lastSafe: lastSafe }; } };
})();
