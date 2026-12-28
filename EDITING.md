# Editing the project page

[Edit README.md on GitHub](https://github.com/QuitHub/xmas-2026/edit/main/README.md). Write between the two story comments near the top. Use Preview before committing. A commit to this repository is public, including its history.

Use blank lines between paragraphs, `##` or `###` for headings and `- ` for lists. The drawing page reads this part of the README as plain text with those three formatting options. Other Markdown stays literal on the page. The project file list below the second comment is separate.

## Preview

Open `index.html` directly for the drawing on its own. To see the text as well, serve this directory locally.

```sh
python3 -m http.server 8000 --bind 127.0.0.1
```

Open [the local preview](http://127.0.0.1:8000/). Refresh after saving. There is no publishing workflow in this repository. To host it later, copy just `index.html` and `README.md` into the same directory on a static site. The drawing, controls and styles live in the HTML. The code links go to GitHub.

## Credits and privacy

Keep the personal account in the maker’s own words. Record any later AI drafting or editing separately from help with electronics, code and diagrams. Check permissions and credits for artwork before adding it.

Keep drafts, identifying photos, network labels, device settings, serial output, binaries and pairing details outside the public repository. Review the staged diff, including filenames, before committing.
