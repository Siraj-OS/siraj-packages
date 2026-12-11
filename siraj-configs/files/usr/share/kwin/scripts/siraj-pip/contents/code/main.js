/*
 * Siraj OS Picture-in-Picture (PiP) KWin 6 Script
 * Keeps PiP windows above all others, across all virtual desktops,
 * scaled between small and medium and placed at bottom-right on any screen.
 */

var appliedWindows = new WeakSet();

function isPipWindow(win) {
    if (!win || !win.normalWindow) {
        return false;
    }
    var title = (win.caption || "").toString().toLowerCase();
    return (
        title.indexOf("picture-in-picture") !== -1 ||
        title.indexOf("picture in picture") !== -1 ||
        title.indexOf("صورة داخل صورة") !== -1
    );
}

function applyPipLayout(win) {
    if (!isPipWindow(win) || appliedWindows.has(win)) {
        return;
    }
    appliedWindows.add(win);

    win.keepAbove = true;
    win.onAllDesktops = true;

    var area = workspace.clientArea(KWin.PlacementArea, win);
    if (!area || area.width <= 0 || area.height <= 0) {
        return;
    }

    // Small-to-medium scale proportional to current screen width (360..520 px)
    var targetW = Math.round(Math.min(520, Math.max(360, area.width * 0.25)));
    var cur = win.frameGeometry;
    var aspect = (cur && cur.width > 0 && cur.height > 0) ? (cur.height / cur.width) : (9 / 16);
    if (aspect < 0.4 || aspect > 1.2) {
        aspect = 9 / 16;
    }
    var targetH = Math.round(Math.min(area.height * 0.42, targetW * aspect));
    var margin = 16;

    win.frameGeometry = {
        x: Math.round(area.x + area.width - targetW - margin),
        y: Math.round(area.y + area.height - targetH - margin),
        width: targetW,
        height: targetH
    };
}

function attachWindow(win) {
    if (!win) {
        return;
    }
    applyPipLayout(win);
    if (win.captionChanged) {
        win.captionChanged.connect(function () {
            applyPipLayout(win);
        });
    }
}

workspace.windowAdded.connect(attachWindow);
workspace.windowList().forEach(attachWindow);
