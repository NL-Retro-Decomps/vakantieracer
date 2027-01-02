/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 The Grachten Racer decomp contributors
 * Copyright (C) 2027 The vakantieracer contributors
 * Additional attribution term under GPL section 7(b): see NOTICE.md
 * From the port of Grachten Racer (https://github.com/NL-Retro-Decomps/grachtenracer), changed for this game.
 */
'use strict';
// The browser version without its looks: where the player's files are kept, starting and stopping, and full screen.
// index.html next to this file is the plainest page around it.
//
//   const game = new VakantieRacer({log: text => ..., loading: isLoading => ...});
//   if (!await game.open()) await game.importFiles(files, part => ...);
//   const problem = await game.play(fullScreen);
//
// The page needs a <canvas id="canvas" width="1" height="1"> that no style gives a size: while the game runs it covers
// the whole page. importFiles needs cd.js for CD images, and the saved games as a file need
// savedgames.js.
//
// The menu, the race and the menu after it are one program that starts anew for each, as in the other versions
// (main.cpp). The files of the game stay in memory in between.

// The browser's own storage, with the files of the game and those that it writes apart.
class VakantieStorage {
    async open() {
        this.database = await new Promise((resolve, reject) => {
            const request = indexedDB.open('vakantieracer', 1);
            request.onupgradeneeded = () => {
                request.result.createObjectStore('game');
                request.result.createObjectStore('saves');
            };
            request.onsuccess = () => resolve(request.result);
            request.onerror = () => reject(request.error);
        });
    }

    // Everything of a store: a Map from the name to the bytes.
    read(store) {
        return new Promise((resolve, reject) => {
            const files = new Map();
            const transaction = this.database.transaction(store);
            transaction.objectStore(store).openCursor().onsuccess = ({target}) => {
                const cursor = target.result;
                if (cursor) {
                    files.set(cursor.key, cursor.value);
                    cursor.continue();
                }
            };
            transaction.oncomplete = () => resolve(files);
            transaction.onabort = () => reject(transaction.error);
        });
    }

    // Puts these files there instead of what was there: all of it, or nothing when that fails.
    write(store, files) {
        return new Promise((resolve, reject) => {
            const transaction = this.database.transaction(store, 'readwrite');
            const objects = transaction.objectStore(store);
            objects.clear();
            for (const [name, bytes] of files) {
                objects.put(bytes, name);
            }
            transaction.oncomplete = () => resolve();
            transaction.onabort = () =>
                reject(transaction.error || new Error('The browser could not store the files.'));
        });
    }
}

class VakantieRacer {
    constructor({base = '', log = () => {}, loading = () => {}} = {}) {
        this.base = base;
        this.log = log;
        this.onLoading = loading;
        this.storage = new VakantieStorage();
        this.files = new Map(); // of the game: 'MenuData/menu.ini' and so on
        this.saves = new Map();
        this.isPlaying = false;
        this.swallowsEnter = false;
        this.module = null; // while a part runs
        window.addEventListener('keydown', event => this.handleKey(event), true);
        window.addEventListener('keyup', event => this.handleKey(event), true);
        // Ctrl is a key of the game, and Ctrl+W closes the page.
        window.addEventListener('beforeunload', event => {
            if (this.isPlaying) {
                event.preventDefault();
            }
        });
        document.addEventListener('visibilitychange', () => this.keepSaves());
        document.addEventListener('fullscreenchange', () => this.fullScreenChanged());
    }

    // Loads the program and what this browser kept. True when the game's files are there.
    async open() {
        await new Promise((resolve, reject) => {
            const script = document.createElement('script');
            script.src = this.base + 'vakantieracer.js';
            script.onload = resolve;
            script.onerror = () => reject(new Error('The game program could not be loaded.'));
            document.head.append(script);
        });
        const response = await fetch(this.base + 'vakantieracer.wasm');
        if (!response.ok) {
            throw new Error('The game program could not be loaded.');
        }
        this.program = await WebAssembly.compile(await response.arrayBuffer());
        await this.storage.open();
        this.files = await this.storage.read('game');
        this.saves = await this.storage.read('saves');
        return this.files.size > 0;
    }

    // Copies the game from File objects: a folder from <input type="file" webkitdirectory>, which is the folder of the
    // installed game, the CD or its folder data; or a CD image. progress gets a number from 0 to 1.
    async importFiles(chosen, progress = () => {}) {
        let all = Array.from(chosen, file => ({path: file.webkitRelativePath || file.name, file}));
        if (!all.length) {
            throw new Error('Choose a file first.');
        }
        if (!all.some(({file}) => file.webkitRelativePath)) {
            let files = null;
            for (const {file} of all) {
                files = files || await VakantieCD.open(file);
            }
            if (!files) {
                throw new Error(`${all[0].path} is not a CD image.`);
            }
            all = files;
        }
        const wanted = VakantieRacer.chooseFiles(all);
        const total = wanted.reduce((sum, {file}) => sum + file.size, 0);
        const files = new Map();
        let done = 0;
        for (const {name, file} of wanted) {
            files.set(name, new Uint8Array(await file.arrayBuffer()));
            done += file.size;
            progress(done / total);
        }
        await this.storage.write('game', files);
        this.files = files;
        // Or the browser may throw it away when the disk is full.
        if (navigator.storage && navigator.storage.persist) {
            navigator.storage.persist().catch(() => {});
        }
    }

    // [{path, file}] to [{name, file}]: what is in the folder of the game, from there.
    static chooseFiles(all) {
        const has = (folder, name) => all.some(({path}) => path.toLowerCase() === (folder + name).toLowerCase());
        const folders = all.filter(({path}) => /(^|\/)raser\.ini$/i.test(path))
            .map(({path}) => path.slice(0, -'raser.ini'.length))
            .filter(folder => has(folder, 'rcs.ind') && has(folder, 'rcs.img') && has(folder, 'MenuData/Menu.exe'))
            .sort((a, b) => a.length - b.length);
        if (!folders.length) {
            throw new Error(
                'Vakantie Racer is not in there. Choose the folder in which the game is installed, or the CD.');
        }
        const unused = /^(spel\.dat|vracer\.exe|debug\.txt)$/i;
        return all.filter(({path}) => path.startsWith(folders[0]))
            .map(({path, file}) => ({name: path.slice(folders[0].length), file}))
            .filter(({name}) => !unused.test(name));
    }

    // Removes the game's files from the browser. The saved games stay.
    async forget() {
        await this.storage.write('game', new Map());
        this.files = new Map();
    }

    // Whether there are players in this browser.
    hasSavedGames() {
        return Array.from(this.saves.keys()).some(VakantieSaves.isPlayer);
    }

    // The players, settings and records as one .zip file, a Blob.
    exportSavedGames() {
        return VakantieSaves.pack(this.saves);
    }

    // Puts back what exportSavedGames gave, or single files of a save folder. Reads and checks them first, and write()
    // stores them. Not while the game runs.
    async readSavedGames(chosen) {
        const {files, isAll} = await VakantieSaves.open(chosen);
        return {
            write: async () => {
                const names = new Set(Array.from(files.keys(), name => name.toLowerCase()));
                const kept = isAll ? [] : Array.from(this.saves).filter(([name]) => !names.has(name.toLowerCase()));
                const saves = new Map([...kept, ...files]);
                await this.storage.write('saves', saves);
                this.saves = saves;
            },
        };
    }

    // From a click or a key: a browser gives sound and full screen only then. Comes back when the player stops, with a
    // text when something went wrong.
    async play(isFullScreen = false, options = []) {
        const RACE = 40; // as in main.cpp
        if (!document.createElement('canvas').getContext('webgl2')) {
            return 'This browser can not draw the game: it has no WebGL 2, or that is off.';
        }
        this.isPlaying = true;
        const saving = setInterval(() => this.keepSaves(), 5000);
        if (isFullScreen) {
            this.toggleFullScreen();
        }
        try {
            for (let menu = 'menu';; menu = 'results') {
                const code = await this.runPart(menu, options);
                if (code !== RACE) {
                    return code ? `The menu stopped with error ${code}.` : '';
                }
                // The menu comes back in any case, as in the original.
                const raceCode = await this.runPart('race', options);
                if (raceCode) {
                    this.log(`The race stopped with error ${raceCode}.`);
                }
            }
        }
        catch (error) {
            this.log(error.stack || String(error));
            return `The game stopped with an error: ${error.message || error}`;
        }
        finally {
            this.isPlaying = false;
            clearInterval(saving);
            this.onLoading(false);
            this.replaceCanvas(false);
            if (document.fullscreenElement) {
                document.exitFullscreen().catch(() => {});
            }
        }
    }

    // A part begins with a canvas that nothing was drawn on. Over the whole page, when there is something to show.
    replaceCanvas(isShown) {
        const old = document.getElementById('canvas');
        const canvas = old.cloneNode(false);
        canvas.removeAttribute('style');
        canvas.width = canvas.height = 1;
        if (isShown) {
            canvas.style.cssText = 'position: fixed; top: 0; left: 0; width: 100vw; height: 100vh;';
        }
        old.replaceWith(canvas);
        return canvas;
    }

    // Gives the number that the program ends with.
    async runPart(part, options) {
        this.onLoading(true);
        const canvas = this.replaceCanvas(true);
        if (part === 'race') {
            canvas.style.cursor = 'none';
        }
        let end;
        let fail;
        const ended = new Promise((resolve, reject) => {
            end = resolve;
            fail = reject;
        });
        const module = await createVakantieRacer({
            canvas,
            print: this.log,
            printErr: this.log,
            instantiateWasm: (imports, done) => {
                WebAssembly.instantiate(this.program, imports).then(instance => done(instance, this.program), fail);
                return {};
            },
            onExit: end,
            onAbort: reason => fail(new Error(String(reason))),
        });
        // An error in a picture after the first isn't in callMain.
        const onError = ({error}) => error instanceof WebAssembly.RuntimeError && fail(error);
        window.addEventListener('error', onError);
        let stopListening = () => {};
        try {
            this.fill(module.FS, '/game', this.files);
            this.fill(module.FS, '/saves', this.saves);
            this.module = module;
            // The page gets time to show that it is loading.
            await new Promise(resolve => requestAnimationFrame(() => setTimeout(resolve)));
            stopListening = this.noteListeners(
                () => module.callMain(['--game', '/game', '--save', '/saves', '--only', part, ...options]));
            this.onLoading(false);
            return await ended;
        }
        finally {
            window.removeEventListener('error', onError);
            stopListening();
            await this.keepSaves();
            this.module = null;
            if (module.SDL3 && module.SDL3.audioContext) {
                module.SDL3.audioContext.close();
            }
            const context = canvas.getContext('webgl2');
            const extension = context && context.getExtension('WEBGL_lose_context');
            if (extension) {
                extension.loseContext(); // a browser keeps only a few of them
            }
        }
    }

    // SDL counts on one program for each page, and never removes what it listens to outside the canvas. That would also
    // keep the whole memory of the program. Calls start, and gives a function that removes what start listens to.
    noteListeners(start) {
        const listeners = [];
        const add = EventTarget.prototype.addEventListener;
        EventTarget.prototype.addEventListener = function(type, listener, options) {
            listeners.push([this, type, listener, options]);
            return add.call(this, type, listener, options);
        };
        try {
            start();
        }
        finally {
            EventTarget.prototype.addEventListener = add;
        }
        return () => listeners.forEach(([target, ...rest]) => target.removeEventListener(...rest));
    }

    // The program uses these bytes themselves and not a copy, so it costs no time and memory. It only reads them.
    fill(FS, folder, files) {
        FS.mkdirTree(folder);
        for (const [name, bytes] of files) {
            const path = `${folder}/${name}`;
            FS.mkdirTree(path.slice(0, path.lastIndexOf('/')));
            FS.writeFile(path, folder === '/game' ? bytes : bytes.slice(), {canOwn: true});
        }
    }

    // Stores what the program wrote, when that is something new.
    async keepSaves() {
        if (!this.module) {
            return;
        }
        const {FS} = this.module;
        const saves = new Map();
        for (const name of FS.readdir('/saves')) {
            if (!/^\.|^debug\.txt$/i.test(name)) {
                saves.set(name, FS.readFile(`/saves/${name}`));
            }
        }
        const isSame = (a, b) => b && a.length === b.length && a.every((byte, i) => byte === b[i]);
        if (saves.size === this.saves.size &&
            Array.from(saves).every(([name, bytes]) => isSame(bytes, this.saves.get(name)))) {
            return;
        }
        this.saves = saves;
        try {
            await this.storage.write('saves', saves);
        }
        catch (error) {
            this.log(`The game could not be saved: ${error.message || error}`);
        }
    }

    // Alt+Enter, as in the other versions. The game doesn't get that Enter, also not when it is held longer than Alt.
    handleKey(event) {
        if (!this.isPlaying || event.key !== 'Enter') {
            return;
        }
        if (event.type === 'keydown' && event.altKey && !event.repeat) {
            this.swallowsEnter = true;
            this.toggleFullScreen();
        }
        if (this.swallowsEnter) {
            event.preventDefault();
            event.stopImmediatePropagation();
        }
        if (event.type === 'keyup') {
            this.swallowsEnter = false;
        }
    }

    // The whole page and not the canvas: the canvas follows the size of the page.
    async toggleFullScreen() {
        try {
            if (document.fullscreenElement) {
                await document.exitFullscreen();
            }
            else {
                await document.documentElement.requestFullscreen();
            }
        }
        catch (error) {
            this.log(`No full screen: ${error.message}`);
        }
    }

    // Escape is a key of the game too. Where the browser can't give it (Firefox, Safari) it leaves full screen first.
    fullScreenChanged() {
        if (document.fullscreenElement && this.isPlaying && navigator.keyboard && navigator.keyboard.lock) {
            navigator.keyboard.lock(['Escape']).catch(() => {});
        }
    }
}

// For the test, in Node.
if (typeof module !== 'undefined') {
    module.exports = VakantieRacer;
}
