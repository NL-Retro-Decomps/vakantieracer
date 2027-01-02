/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 The Grachten Racer decomp contributors
 * Copyright (C) 2027 The vakantieracer contributors
 * Additional attribution term under GPL section 7(b): see NOTICE.md
 * From the port of Grachten Racer (https://github.com/NL-Retro-Decomps/grachtenracer), changed for this game.
 */
'use strict';
(async () => {
    const $ = id => document.getElementById(id);
    const status = text => { $('status').textContent = text; };
    const game = window.game = new VakantieRacer({
        log: text => {
            console.log(text);
            $('log').textContent += text + '\n';
        },
        loading: isLoading => { $('loading').hidden = !isLoading; },
    });
    const show = hasGame => {
        $('pick').hidden = hasGame;
        $('ready').hidden = !hasGame;
        status(hasGame ? 'Ready.' : 'Choose your own copy of the game. It stays in this browser.');
    };
    const pick = id => $(id).addEventListener('change', async () => {
        try {
            await game.importFiles($(id).files, part => status(`Copying the game: ${Math.round(part * 100)}%`));
            show(true);
        }
        catch (error) {
            status(error.message || String(error));
        }
        $(id).value = ''; // so that the same choice counts again
    });
    pick('folder');
    pick('cd');
    // ?options=--seed 1 goes to the program.
    const options = (new URLSearchParams(location.search).get('options') || '').split(' ').filter(option => option);
    const play = async isFullScreen => {
        document.body.classList.add('playing');
        const problem = await game.play(isFullScreen, options);
        document.body.classList.remove('playing');
        status(problem || 'Ready.');
    };
    $('play').addEventListener('click', () => play(false));
    $('fullscreen').addEventListener('click', () => play(true));
    $('forget').addEventListener('click', async () => {
        await game.forget();
        show(false);
    });
    try {
        show(await game.open());
    }
    catch (error) {
        status(error.message || String(error));
    }
})();
