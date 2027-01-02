/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 The Grachten Racer decomp contributors
 * Copyright (C) 2027 The vakantieracer contributors
 * Additional attribution term under GPL section 7(b): see NOTICE.md
 * From the port of Grachten Racer (https://github.com/NL-Retro-Decomps/grachtenracer), changed for this game.
 */
'use strict';
// Reads the player's own CD image in the browser:
//
//   const files = await VakantieCD.open(blob);
//
// blob: an .iso, or the .bin with the data of a CD. files: [{path: 'data/raser.ini', file}] with everything on the CD;
// a file has the size and arrayBuffer() of a Blob. Null when it is no CD image.
const VakantieCD = (() => {
    const SECTOR = 2048;
    const RAW_SECTOR = 2352; // with the sync bytes and error correction
    const MAX_DEPTH = 8; // of folders, as the standard says

    const latin1 = new TextDecoder('windows-1252');
    const viewOf = bytes => new DataView(bytes.buffer, bytes.byteOffset, bytes.byteLength);
    const read = async (blob, from, to) => new Uint8Array(await blob.slice(from, to).arrayBuffer());

    // How the sectors are stored: with 2048 bytes each, or raw.
    async function findLayout(blob) {
        for (const [size, skip] of [[SECTOR, 0], [RAW_SECTOR, 16], [RAW_SECTOR, 24]]) {
            const at = 16 * size + skip;
            const volume = await read(blob, at, at + SECTOR);
            if (volume.length === SECTOR && latin1.decode(volume.subarray(1, 6)) === 'CD001') {
                return {size, skip, volume};
            }
        }
        return null;
    }

    async function readSectors(blob, {size, skip}, sector, length) {
        const count = Math.ceil(length / SECTOR);
        if ((sector + count - 1) * size + skip + (length - (count - 1) * SECTOR) > blob.size) {
            throw new Error('That CD image is not complete.');
        }
        const raw = await read(blob, sector * size, (sector + count) * size);
        if (size === SECTOR) {
            return raw.slice(0, length);
        }
        const data = new Uint8Array(length);
        for (let at = 0, from = skip; at < length; at += SECTOR, from += size) {
            data.set(raw.subarray(from, from + Math.min(SECTOR, length - at)), at);
        }
        return data;
    }

    // [{name, isFolder, sector, size}] of what is in a folder.
    async function readFolder(blob, layout, sector, size) {
        const folder = await readSectors(blob, layout, sector, size);
        const view = viewOf(folder);
        const entries = [];
        for (let at = 0; at + 33 < folder.length;) {
            const length = folder[at];
            if (!length) {
                at = (Math.floor(at / SECTOR) + 1) * SECTOR; // an entry never crosses into the next sector
                continue;
            }
            const name = folder.subarray(at + 33, at + 33 + folder[at + 32]);
            if (name.length > 1 || name[0] > 1) { // those two are the folder itself and the one above it
                entries.push({
                    name: latin1.decode(name).replace(/;\d+$/, '').replace(/\.$/, ''),
                    isFolder: (folder[at + 25] & 2) !== 0,
                    sector: view.getUint32(at + 2, true),
                    size: view.getUint32(at + 10, true),
                });
            }
            at += length;
        }
        return entries;
    }

    async function listFiles(blob, layout, {sector, size}, path, depth, files) {
        for (const entry of await readFolder(blob, layout, sector, size)) {
            if (!entry.isFolder) {
                files.push({
                    path: path + entry.name,
                    file: {
                        size: entry.size,
                        arrayBuffer: async () => (await readSectors(blob, layout, entry.sector, entry.size)).buffer,
                    },
                });
            }
            else if (depth < MAX_DEPTH) {
                await listFiles(blob, layout, entry, `${path}${entry.name}/`, depth + 1, files);
            }
        }
        return files;
    }

    async function open(blob) {
        const layout = await findLayout(blob);
        if (!layout) {
            return null;
        }
        const root = viewOf(layout.volume);
        const entry = {sector: root.getUint32(156 + 2, true), size: root.getUint32(156 + 10, true)};
        return listFiles(blob, layout, entry, '', 0, []);
    }

    return {open};
})();

// For the test, in Node.
if (typeof module !== 'undefined') {
    module.exports = VakantieCD;
}
