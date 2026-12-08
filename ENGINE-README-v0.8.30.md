# ETS2 Dark Mode v0.8.30 — Content Browser empty states and asset-frame polish

Approved baseline: v0.8.29. The horizontal splitter fix is retained. This release adds three independently switchable corrections only in the Content Browser:

- Categories (native tree ID 301): restore native tree colours if reset and fill only the trailing blank client region below the last visible row. Preserve row text, selection, and scrollbars.
- Preview (wx canvas ID 501): leave the native dark scheme and selected models unchanged. Attempt a background correction only when exactly one visible asset list exists, no item is selected, the preview has no child windows, and its entire captured frame is near-white. If capture is unavailable or not uniformly white, leave the native preview untouched.
- Asset-frame borders: the report identifies 4/6/5-pixel left/right/bottom margins between the visible asset wrapper and its enclosing ID 407 host, plus exposed vertical dock gaps. Recompute the bands from live geometry; clip visible children and never paint the asset list or its scrollbars. Repair after native paint/resize/hover and the existing launcher pulse. No new timer or overlay, no layout or input changes. Native drag feedback is not modified while capture is active.

## Install and test
1. Save your map, close ETS2 and all earlier launchers. Extract to a fresh writable folder and run `build.cmd`.
2. Start the editor and `Start-Dark-Mode.cmd`. Search for a term with few results and clear the search. Check Categories and deselect/select a model to test the empty Preview; verify its actual model and thumbnails remain unchanged.
3. Hover over and drag both vertical Content Browser splitters. Check that the asset frame is dark after release. Verify horizontal splitters still work and the rest of the interface is unchanged.
4. If any problem persists, send `%LOCALAPPDATA%\ETS2DarkMode\paint-report-v0830.txt` and `window-report.txt`. The new counters report attempts and successful GDI calls, not proof of visual results.

## Rollback
Close ETS2 and set `BrowserEmptyCategories=0`, `BrowserEmptyPreview=0`, or `BrowserAssetBorders=0` in `build/config.ini` to disable each new correction independently. The older `BlankPreview=0` and `PreserveNativeBrowser=1` remain unchanged. Keep v0.8.29 as a backup.

## Verification and limitations
Portable C++17 tests cover report-derived margins, resized/scaled layouts, excluded regions, empty trailing tree geometry and the full-frame white guard. The original horizontal geometry and title-recognition tests are unchanged and pass. The Windows DLL has not been compiled or run on ETS2 here; the preview correction relies on GDI access to the native rendered canvas and may be skipped if that is unavailable. Transient native drag feedback is intentionally preserved. Existing toolbar, dialogs, scrollbar theming, coordinate status, UI map and Weather Editor exclusion algorithms are not changed. Version identifiers and report names are updated.
