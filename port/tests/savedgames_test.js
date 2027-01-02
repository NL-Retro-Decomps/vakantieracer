/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 The Grachten Racer decomp contributors
 * Copyright (C) 2027 The vakantieracer contributors
 * Additional attribution term under GPL section 7(b): see NOTICE.md
 * From the port of Grachten Racer (https://github.com/NL-Retro-Decomps/grachtenracer), changed for this game.
 */
'use strict';
// The saved games as a .zip file (web/savedgames.js).
const assert = require('node:assert');
const zlib = require('node:zlib');
const VakantieSaves = require('../web/savedgames.js');

const asFile = (name, content) => Object.assign(new Blob([content]), {name});
const PLAYER = Buffer.alloc(238, 3);
const SETTINGS = Buffer.from('; records\r\n[HIGHSCORES]\r\n0=181286\r\n'.repeat(50));
const FILES = [['SaveGame0.rcr', PLAYER], ['menu.ini', SETTINGS]];

// The same as other programs make it: packed, in a folder, with other files.
function makeZip(files, sizeOf = content => content.length) {
    const u16 = value => Buffer.from([value & 255, value >> 8]);
    const u32 = value => Buffer.concat([u16(value & 0xffff), u16(value >>> 16)]);
    const parts = [];
    const central = [];
    let at = 0;
    for (const [name, content] of files) {
        const packed = zlib.deflateRawSync(content);
        const same = Buffer.concat([u16(20), u16(0), u16(8), u32(0), u32(zlib.crc32(content)), u32(packed.length),
            u32(sizeOf(content)), u16(name.length)]);
        parts.push(u32(0x04034b50), same, u16(4), Buffer.from(name), Buffer.alloc(4), packed);
        central.push(u32(0x02014b50), u16(20), same, Buffer.alloc(12), u32(at), Buffer.from(name));
        at = Buffer.concat(parts).length;
    }
    const list = Buffer.concat(central);
    return Buffer.concat([...parts, list, u32(0x06054b50), u32(0), u16(files.length), u16(files.length),
        u32(list.length), u32(at), u16(4), Buffer.from('note')]);
}

(async () => {
    const check = ({files}, expected) => {
        assert.deepStrictEqual(Array.from(files.keys()), expected.map(([name]) => name));
        expected.forEach(([name, content]) => assert.ok(content.equals(Buffer.from(files.get(name)))));
    };
    // The log and other files don't come along.
    const all = new Map([...FILES, ['debug.txt', Buffer.from('log')]]);
    const zip = Buffer.from(await VakantieSaves.pack(all).arrayBuffer());
    const own = await VakantieSaves.open([asFile('saved.zip', zip)]);
    check(own, FILES);
    assert.strictEqual(own.isAll, true);

    check(await VakantieSaves.open([asFile('again.zip', makeZip([['My games/', Buffer.alloc(0)],
        ['My games/SAVEGAME1.RCR', PLAYER], ['My games/menu.ini', SETTINGS], ['My games/readme.txt', PLAYER]]))]),
        [['SAVEGAME1.RCR', PLAYER], ['menu.ini', SETTINGS]]);

    const single = await VakantieSaves.open([asFile('SaveGame3.rcr', PLAYER)]);
    check(single, [['SaveGame3.rcr', PLAYER]]);
    assert.strictEqual(single.isAll, false);

    const refuses = (name, content, message) =>
        assert.rejects(VakantieSaves.open([asFile(name, content)]), message);
    await refuses('notes.txt', 'hello', /no players/);
    await refuses('menu.ini', SETTINGS, /no players/);
    await refuses('SaveGame0.rcr', 'short', /not a file of the game/);
    await refuses('other.zip', makeZip([FILES[0], ['menu.ini', Buffer.from('hello')]]), /menu\.ini in there is not/);
    await refuses('cut.zip', zip.subarray(0, zip.length - 30), /damaged/);
    await refuses('wrong.zip', makeZip([FILES[0]], content => content.length - 1), /damaged/);
    const changed = Buffer.from(zip);
    changed[changed.indexOf('181286')] ^= 1;
    await refuses('changed.zip', changed, /damaged/);
    console.log('ok');
})().catch(error => {
    console.error(error);
    process.exitCode = 1;
});
