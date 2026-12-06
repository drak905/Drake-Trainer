//=============================================================================
// DrakeVI.js - Vietnamese text for Treasure of Nadia (RPG Maker MV 1.6.1)
//=============================================================================
/*:
 * @plugindesc Drake Vietnamese language pack. Replaces English text at run time from tables in js/plugins/DrakeVI/. No data file is edited.
 * @author Drake
 *
 * @help
 * Text tables (tab separated: English, Vietnamese; a line break is written <NL>):
 *   js/plugins/DrakeVI/vi_stage1.tsv   UI, items, hints, choices, message boxes
 *   js/plugins/DrakeVI/vi_stage2.tsv   other dialogue (optional file)
 *   js/plugins/DrakeVI/vi_stage3.tsv   scene dialogue (optional file)
 * A text that is not in a table stays English. Delete the plugin line to go back to English.
 * Code is plain ES2015 (NW.js 0.29, Chromium 65).
 */
(function () {
    'use strict';

    var VI = window.DrakeVI = {
        version: '1.0.0',
        enabled: true,
        table: Object.create(null),
        files: [],
        count: 0,
        hits: 0,
        misses: Object.create(null),
        missCount: 0
    };

    var DIR = 'js/plugins/DrakeVI/';
    var TABLES = ['vi_stage1.tsv', 'vi_stage2.tsv', 'vi_stage3.tsv', 'vi_extra.tsv'];

    // ---- loading -----------------------------------------------------------
    function readText(path) {
        try {
            var xhr = new XMLHttpRequest();
            xhr.open('GET', path, false);
            xhr.overrideMimeType('text/plain; charset=utf-8');
            xhr.send(null);
            if (xhr.status !== 0 && xhr.status >= 400) { return ''; }
            return xhr.responseText || '';
        } catch (e) {
            return '';
        }
    }

    function loadTable(name) {
        var txt = readText(DIR + name);
        if (!txt) { return 0; }
        if (txt.charCodeAt(0) === 0xFEFF) { txt = txt.slice(1); }
        var lines = txt.split('\n');
        var n = 0;
        for (var i = 0; i < lines.length; i++) {
            var line = lines[i];
            if (line.charAt(line.length - 1) === '\r') { line = line.slice(0, -1); }
            var t = line.indexOf('\t');
            if (t <= 0) { continue; }
            var key = line.slice(0, t).split('<NL>').join('\n');
            var val = line.slice(t + 1).split('<NL>').join('\n');
            if (val) { VI.table[key] = val; n++; }
        }
        VI.files.push(name + ':' + n);
        VI.count += n;
        return n;
    }

    for (var ti = 0; ti < TABLES.length; ti++) { loadTable(TABLES[ti]); }

    // ---- debug log of texts without a translation (only when DrakeVI/debug.flag exists)
    var DEBUG = !!readText(DIR + 'debug.flag');
    var debugBuf = [];
    function noteMissing(kind, text) {
        if (!DEBUG || typeof text !== 'string' || !/[A-Za-z]{3}/.test(text)) { return; }
        var k = kind + '|' + text;
        if (VI.misses[k]) { return; }
        VI.misses[k] = 1;
        VI.missCount++;
        debugBuf.push(k.replace(/\n/g, '<NL>'));
        if (debugBuf.length >= 3) { flushMissing(); }
    }
    function flushMissing() {
        if (!debugBuf.length) { return; }
        try {
            var fs = require('fs');
            var p = require('path').join(require('path').dirname(process.execPath), 'www', 'js', 'plugins', 'DrakeVI', 'missing.log');
            fs.appendFileSync(p, debugBuf.join('\n') + '\n', 'utf8');
        } catch (e) { /* no node: ignore */ }
        debugBuf = [];
    }
    VI.flushMissing = flushMissing;

    // ---- lookup ------------------------------------------------------------
    // Exact key first; then the same text without its outer white space (spaces are kept).
    function lookup(text) {
        var v = VI.table[text];
        if (v !== undefined) { return v; }
        var m = /^(\s*)([\s\S]*?)(\s*)$/.exec(text);
        if (m && m[2] && (m[1] || m[3])) {
            v = VI.table[m[2]];
            if (v !== undefined) { return m[1] + v + m[3]; }
        }
        return undefined;
    }

    // Fonts without Vietnamese letters are replaced by the game font inside translated text.
    var FONT_FIX = /<(BlackChancery|Allura|Annie Use Your Telescope|Materhorn NF)>/g;
    function fixFonts(s) { return s.replace(FONT_FIX, '<GameFont>'); }

    function tr(text, kind) {
        if (!VI.enabled || typeof text !== 'string' || text.length === 0) { return text; }
        var v = lookup(text);
        if (v === undefined) { noteMissing(kind || 'ui', text); return text; }
        VI.hits++;
        return fixFonts(v);
    }
    VI.tr = tr;

    // ---- dialogue (variable 21 = "SpeakerCode.text") ----------------------
    var flag25 = false; // true while the last variable 21 text was translated
    var VAR_UI = { 107: 1, 111: 1, 112: 1, 113: 1, 114: 1, 115: 1 };

    function dialogue(value) {
        flag25 = false;
        var dot = value.indexOf('.');
        if (dot < 0) { return value; }
        var text = value.slice(dot + 1);
        if (!text || text.charAt(0) === '/') { return value; }
        var v = lookup(text);
        if (v === undefined) { noteMissing('dlg', text); return value; }
        VI.hits++;
        flag25 = true;
        return value.slice(0, dot + 1) + fixFonts(v);
    }

    // After the game replaced name tokens (2Hero, 3Kaley ...), English leftovers are fixed.
    function fixTokens(s) {
        return s
            .replace(/\bfriend's mom\b/g, 'm\u1EB9 c\u1EE7a b\u1EA1n')
            .replace(/\bfriend\b/g, 'b\u1EA1n')
            .replace(/\bYou\b/g, 'b\u1EA1n')
            .replace(/\b(My|Me)\b/g, 't\u00F4i')
            .replace(/([A-Za-z\u00C0-\u1EF9]{2,})['\u2019]s\b/g, '$1');
    }

    var _setValue = Game_Variables.prototype.setValue;
    Game_Variables.prototype.setValue = function (variableId, value) {
        if (VI.enabled && typeof value === 'string') {
            if (variableId === 21) {
                value = dialogue(value);
            } else if (variableId === 25) {
                if (flag25) { value = fixTokens(value); }
            } else if (VAR_UI[variableId]) {
                value = tr(value, 'var' + variableId);
            }
        }
        _setValue.call(this, variableId, value);
    };

    // ---- classic message boxes and choices --------------------------------
    var WRAP = '<WordWrap>';
    var _allText = Game_Message.prototype.allText;
    Game_Message.prototype.allText = function () {
        var raw = _allText.call(this);
        if (!VI.enabled || !raw) { return raw; }
        var wrapped = raw.indexOf(WRAP) === 0;
        var key = wrapped ? raw.split(WRAP).join('') : raw;
        var v = lookup(key);
        if (v === undefined) { noteMissing('msg', key); return raw; }
        VI.hits++;
        v = fixFonts(v);
        return wrapped ? WRAP + v : v;
    };

    var _setChoices = Game_Message.prototype.setChoices;
    Game_Message.prototype.setChoices = function (choices, defaultType, cancelType) {
        if (VI.enabled && Array.isArray(choices)) {
            choices = choices.map(function (c) { return tr(c, 'choice'); });
        }
        _setChoices.call(this, choices, defaultType, cancelType);
    };

    // ---- database: system terms and items ---------------------------------
    function trObject(o, fields, kind) {
        if (!o) { return; }
        for (var i = 0; i < fields.length; i++) {
            if (typeof o[fields[i]] === 'string') { o[fields[i]] = tr(o[fields[i]], kind); }
        }
    }
    function trList(a, kind) {
        if (!Array.isArray(a)) { return; }
        for (var i = 0; i < a.length; i++) { if (typeof a[i] === 'string') { a[i] = tr(a[i], kind); } }
    }

    var _onLoad = DataManager.onLoad;
    DataManager.onLoad = function (object) {
        _onLoad.call(this, object);
        if (!VI.enabled) { return; }
        if (typeof $dataSystem !== 'undefined' && object === $dataSystem && !object._drakeVI) {
            object._drakeVI = true;
            var t = object.terms;
            if (t) {
                trList(t.basic, 'term'); trList(t.commands, 'term'); trList(t.params, 'term');
                if (t.messages) { for (var k in t.messages) { if (typeof t.messages[k] === 'string') { t.messages[k] = tr(t.messages[k], 'term'); } } }
            }
            if (typeof object.currencyUnit === 'string') { object.currencyUnit = tr(object.currencyUnit, 'term'); }
        } else if (typeof $dataItems !== 'undefined' && object === $dataItems && Array.isArray(object)) {
            for (var i = 0; i < object.length; i++) { trObject(object[i], ['name', 'description'], 'item'); }
        }
    };

    // ---- any drawn string (menu commands, plugin windows, HUD labels) ------
    var _drawText = Bitmap.prototype.drawText;
    Bitmap.prototype.drawText = function (text, x, y, maxWidth, lineHeight, align) {
        if (VI.enabled && typeof text === 'string' && text.length > 1 && text.length < 120) {
            var v = VI.table[text];
            if (v !== undefined) { text = v; VI.hits++; }
        }
        _drawText.call(this, text, x, y, maxWidth, lineHeight, align);
    };

    // ---- end ----------------------------------------------------------------
    window.addEventListener('beforeunload', flushMissing);
    if (typeof console !== 'undefined') { console.log('DrakeVI ' + VI.version + ' tables: ' + VI.files.join(', ')); }
})();
