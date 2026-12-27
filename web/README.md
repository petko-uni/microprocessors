# Dungeon Crawler on the web

The desktop version, compiled to WebAssembly with Emscripten.

## Publish on GitHub Pages

1. Commit `web/`, `desktop/` and `.github/workflows/pages.yml`, then push.
2. In the repository: Settings > Pages > Source > **GitHub Actions**.
3. Watch the "Web version" run under Actions. It prints the page's address,
   normally `https://<user>.github.io/<repository>/`.

If step 2 was done after the push, run the workflow again from the Actions tab.

## Build it yourself

With [emsdk](https://emscripten.org/docs/getting_started/downloads.html)
activated:

    make -C web serve     # then open http://localhost:8000

## Controls and saving

Arrows or WASD move, Enter or Space selects and pauses, Shift opens god mode,
and tapping Ctrl shows the controls (which also pauses).

The browser keeps the high score and any settings changed in god mode. While
changed settings are saved, high scores don't count. "Reset everything" in god
mode removes them. The cheat switches are not saved.

A `desktop/overrides.cfg` present when the page is built is included in it.
