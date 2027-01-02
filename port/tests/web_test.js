/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 The Grachten Racer decomp contributors
 * Copyright (C) 2027 The vakantieracer contributors
 * Additional attribution term under GPL section 7(b): see NOTICE.md
 * From the port of Grachten Racer (https://github.com/NL-Retro-Decomps/grachtenracer), changed for this game.
 */
'use strict';
// Reading CD images (web/cd.js) and finding the game (web/game.js), with a small disc of our own.
const assert = require('node:assert');
const VakantieCD = require('../web/cd.js');
const VakantieRacer = require('../web/game.js');

const SECTOR = 2048;

// files: {name: content}, or {name: {...}} for a folder.
function makeDisc(files) {
    const entry = (name, sector, size, folder) => {
        const bytes = Buffer.alloc(33 + name.length + (name.length % 2 ? 0 : 1));
        bytes[0] = bytes.length;
        bytes.writeUInt32LE(sector, 2);
        bytes.writeUInt32LE(size, 10);
        bytes[25] = folder ? 2 : 0;
        bytes[32] = name.length;
        bytes.write(name, 33, 'latin1');
        return bytes;
    };
    const pad = bytes => Buffer.concat([bytes, Buffer.alloc((SECTOR - bytes.length % SECTOR) % SECTOR)]);
    const contents = [];
    let sector = 20;
    const store = content => {
        const at = sector;
        contents.push(pad(content));
        sector += contents[contents.length - 1].length / SECTOR;
        return at;
    };
    const makeEntries = folder => Buffer.concat(Object.entries(folder).map(([name, content]) => {
        if (Buffer.isBuffer(content)) {
            return entry(name, store(content), content.length, false);
        }
        // As on a real disc, a folder comes before what is in it.
        const slot = contents.length;
        const at = store(Buffer.alloc(SECTOR));
        contents[slot] = pad(makeEntries(content));
        return entry(name, at, SECTOR, true);
    }));
    // The files are named in the second sector of the main folder.
    const entries = makeEntries(files);
    const volume = Buffer.alloc(SECTOR);
    volume.write('\x01CD001\x01', 0, 'latin1');
    entry('\0', 18, 2 * SECTOR).copy(volume, 156);
    return Buffer.concat([Buffer.alloc(16 * SECTOR), volume, Buffer.alloc(SECTOR), pad(entry('\0', 18, 2 * SECTOR)),
        pad(entries), ...contents]);
}

function makeRaw(disc, skip) {
    const sectors = [];
    for (let at = 0; at < disc.length; at += SECTOR) {
        const raw = Buffer.alloc(2352, 0xee);
        disc.copy(raw, skip, at, at + SECTOR);
        sectors.push(raw);
    }
    return Buffer.concat(sectors);
}

(async () => {
    const big = Buffer.from(Array.from({length: 3 * SECTOR + 100}, (_, i) => i * 7 & 255));
    const game = {
        'raser.ini;1': Buffer.from('settings'),
        'RCS.IND;1': Buffer.from('list'),
        'rcs.IMG;1': big,
        'spel.dat;1': Buffer.from('the original program, which the port has no use for'),
        MenuData: {'Menu.exe;1': Buffer.from('forms'), 'menu.ini;1': Buffer.alloc(SECTOR, 5)},
    };
    const disc = makeDisc({'AUTORUN.INF;1': Buffer.from('x'), data: game});
    const names = ['raser.ini', 'RCS.IND', 'rcs.IMG', 'MenuData/Menu.exe', 'MenuData/menu.ini'];

    for (const image of [disc, makeRaw(disc, 16), makeRaw(disc, 24)]) {
        const chosen = VakantieRacer.chooseFiles(await VakantieCD.open(new Blob([image])));
        assert.deepStrictEqual(chosen.map(({name}) => name).sort(), names.slice().sort());
        const file = chosen.find(({name}) => name === 'rcs.IMG').file;
        assert.strictEqual(file.size, big.length);
        assert.ok(big.equals(Buffer.from(await file.arrayBuffer())));
    }

    // No CD, and one that is cut off.
    assert.strictEqual(await VakantieCD.open(new Blob([Buffer.alloc(100000)])), null);
    assert.strictEqual(await VakantieCD.open(new Blob(['short'])), null);
    for (const end of [22 * SECTOR, disc.length - SECTOR]) {
        await assert.rejects(async () => {
            for (const {file} of await VakantieCD.open(new Blob([disc.subarray(0, end)]))) {
                await file.arrayBuffer();
            }
        }, /not complete/);
    }

    // A folder that the player chose: the installed game, or something else.
    const inFolder = list => list.map(path => ({path, file: {size: 1}}));
    const installed = VakantieRacer.chooseFiles(inFolder(
        names.map(name => `Mijn spél/${name}`).concat('other/raser.ini')));
    assert.deepStrictEqual(installed.map(({name}) => name), names);
    assert.throws(() => VakantieRacer.chooseFiles(inFolder(['a/raser.ini', 'a/rcs.ind'])), /not in there/);
    console.log('ok');
})().catch(error => {
    console.error(error);
    process.exitCode = 1;
});
