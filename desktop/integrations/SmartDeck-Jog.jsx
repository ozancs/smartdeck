#target aftereffects
(function () {
    var directory = Folder(Folder.userData.fsName + "/SmartDeckJog");
    if (!directory.exists && !directory.create()) { alert("Cannot create the SmartDeck jog folder."); return; }
    if ($.global.smartDeckJogTask) app.cancelTask($.global.smartDeckJogTask);
    var session = "", lastTotal = 0, lastBeat = 0, lastSequence = -1;
    $.global.smartDeckJogTick = function () {
        var now = new Date().getTime();
        if (now - lastBeat >= 1000) {
            var beat = File(directory.fsName + "/ready");
            if (!beat.open("w")) return;
            beat.write(String(now)); beat.close(); lastBeat = now;
        }
        var state = File(directory.fsName + "/dial");
        if (!state.exists || !state.open("r")) return;
        var fields = state.read().split(" "); state.close();
        if (fields.length !== 4) return;
        var seq = Number(fields[1]), total = Number(fields[2]), timestamp = Number(fields[3]);
        if (!isFinite(total) || !isFinite(seq) || !isFinite(timestamp)) return;
        if (session !== fields[0]) { session = fields[0]; lastTotal = 0; lastSequence = -1; }
        if (seq <= lastSequence) return;
        var delta = total - lastTotal; lastTotal = total; lastSequence = seq;
        var comp = app.project && app.project.activeItem;
        if (!(comp instanceof CompItem) || now - timestamp > 750 || !delta) return;
        var frame = Math.round(comp.time / comp.frameDuration) + delta;
        var last = Math.max(0, Math.round(comp.duration / comp.frameDuration) - 1);
        comp.time = Math.min(last, Math.max(0, frame)) * comp.frameDuration;
    };
    $.global.smartDeckJogTask = app.scheduleTask("$.global.smartDeckJogTick()", 50, true);
})();
