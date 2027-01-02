/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 The Grachten Racer decomp contributors
 * Copyright (C) 2027 The vakantieracer contributors
 * Additional attribution term under GPL section 7(b): see NOTICE.md
 * From the port of Grachten Racer (https://github.com/NL-Retro-Decomps/grachtenracer), changed for this game.
 */
'use strict';
// The saved games as one .zip file, with the files that the other versions have in their save folder too.
const VakantieSaves = (() => {
    // The players, and the settings with the records.
    const PLAYER = /^b?SaveGame\d+\.rcr$/i;
    const SETTINGS = /^(menu|game|raser|controller)\.ini$/i;
    const PLAYER_SIZE = 238; // bytes, as in menu/data.cpp
    const MAX_SIZE = 1 << 20; // they are a few kilobytes
    const LOCAL = 0x04034b50;
    const CENTRAL = 0x02014b50;
    const END = 0x06054b50;

    const latin1 = new TextDecoder('windows-1252');
    const viewOf = bytes => new DataView(bytes.buffer, bytes.byteOffset, bytes.byteLength);
    const baseName = path => path.split(/[\\/]/).pop();
    const isSaved = name => PLAYER.test(name) || SETTINGS.test(name);
    const isPlayer = name => PLAYER.test(name);

    function crc32(bytes) {
        let crc = -1;
        for (const byte of bytes) {
            crc ^= byte;
            for (let bit = 0; bit < 8; bit++) {
                crc = crc >>> 1 ^ (crc & 1 ? 0xedb88320 : 0);
            }
        }
        return ~crc >>> 0;
    }

    // [size in bytes, value]...
    function fields(...list) {
        const bytes = new Uint8Array(list.reduce((sum, [size]) => sum + size, 0));
        const view = viewOf(bytes);
        let at = 0;
        for (const [size, value] of list) {
            if (size === 2) {
                view.setUint16(at, value, true);
            }
            else {
                view.setUint32(at, value, true);
            }
            at += size;
        }
        return bytes;
    }

    // files: a Map from the name to the bytes. Gives a Blob.
    function pack(files, now = new Date()) {
        const time = now.getHours() << 11 | now.getMinutes() << 5 | now.getSeconds() >> 1;
        const date = now.getFullYear() - 1980 << 9 | now.getMonth() + 1 << 5 | now.getDate();
        const parts = [];
        const central = [];
        const saved = Array.from(files).filter(([name]) => isSaved(name));
        let at = 0;
        for (const [name, content] of saved) {
            const letters = new TextEncoder().encode(name);
            // Version 2.0, no flags, stored as it is.
            const same = [[2, 20], [2, 0], [2, 0], [2, time], [2, date], [4, crc32(content)], [4, content.length],
                [4, content.length], [2, letters.length], [2, 0]];
            central.push(fields([4, CENTRAL], [2, 20], ...same, [2, 0], [2, 0], [2, 0], [4, 0], [4, at]), letters);
            parts.push(fields([4, LOCAL], ...same), letters, content);
            at += 30 + letters.length + content.length;
        }
        const size = central.reduce((sum, part) => sum + part.length, 0);
        const end = fields([4, END], [2, 0], [2, 0], [2, saved.length], [2, saved.length], [4, size], [4, at], [2, 0]);
        return new Blob([...parts, ...central, end], {type: 'application/zip'});
    }

    // At most size bytes, so that a small file can't fill the memory. Null when it can't be unpacked.
    async function inflate(bytes, size) {
        const reader = new Blob([bytes]).stream().pipeThrough(new DecompressionStream('deflate-raw')).getReader();
        const content = new Uint8Array(size);
        let at = 0;
        try {
            for (let part = await reader.read(); !part.done; part = await reader.read()) {
                if (at + part.value.length > size) {
                    reader.cancel().catch(() => {});
                    return null;
                }
                content.set(part.value, at);
                at += part.value.length;
            }
        }
        catch {
            return null;
        }
        return at === size ? content : null;
    }

    // [[name, bytes]] of every file in a .zip that has the name of a saved one, also when somebody packed it again.
    async function unpack(bytes) {
        const damaged = () => new Error('That .zip file is damaged.');
        const view = viewOf(bytes);
        let end = bytes.length - 22;
        while (end >= 0 && view.getUint32(end, true) !== END) {
            end--;
        }
        if (end < 0) {
            throw damaged();
        }
        const files = [];
        let at = view.getUint32(end + 16, true);
        for (let left = view.getUint16(end + 10, true); left > 0; left--) {
            if (at + 46 > end || view.getUint32(at, true) !== CENTRAL) {
                throw damaged();
            }
            const method = view.getUint16(at + 10, true);
            const packed = view.getUint32(at + 20, true);
            const size = view.getUint32(at + 24, true);
            const local = view.getUint32(at + 42, true);
            const nameEnd = at + 46 + view.getUint16(at + 28, true);
            const name = baseName(latin1.decode(bytes.subarray(at + 46, nameEnd)));
            if (isSaved(name) && size <= MAX_SIZE) {
                if (local + 30 > end) {
                    throw damaged();
                }
                const start = local + 30 + view.getUint16(local + 26, true) + view.getUint16(local + 28, true);
                const content = method === 0 ? bytes.slice(start, start + size)
                    : method === 8 ? await inflate(bytes.subarray(start, start + packed), size) : null;
                if (!content || content.length !== size || crc32(content) !== view.getUint32(at + 16, true)) {
                    throw damaged();
                }
                files.push([name, content]);
            }
            at = nameEnd + view.getUint16(at + 30, true) + view.getUint16(at + 32, true);
        }
        return files;
    }

    const isGood = (name, content) =>
        isPlayer(name) ? content.length >= PLAYER_SIZE : /^\s*\[[^\]\r\n]+\]/m.test(latin1.decode(content));

    // chosen: File objects: a .zip, or the files themselves. Gives {files, isAll}: a Map, and whether they are
    // everything that was saved, so that what isn't among them has to go.
    async function open(chosen) {
        const files = new Map();
        let isAll = false;
        for (const file of Array.from(chosen)) {
            if (file.size > MAX_SIZE) {
                throw new Error(`${file.name} is too big for saved games.`);
            }
            const bytes = new Uint8Array(await file.arrayBuffer());
            const isZip = latin1.decode(bytes.subarray(0, 2)) === 'PK';
            isAll = isAll || isZip;
            const found = isZip ? await unpack(bytes) : isSaved(file.name) ? [[file.name, bytes]] : [];
            for (const [name, content] of found) {
                if (!isGood(name, content)) {
                    throw new Error(`${name} in there is not a file of the game.`);
                }
                files.set(name, content);
            }
        }
        if (!Array.from(files.keys()).some(isPlayer)) {
            throw new Error('There are no players in that file.');
        }
        return {files, isAll};
    }

    return {isPlayer, pack, open};
})();

// For the test, in Node.
if (typeof module !== 'undefined') {
    module.exports = VakantieSaves;
}
