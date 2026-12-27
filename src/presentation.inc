// SPDX-License-Identifier: MPL-2.0
void View::launchBadge(float x, float y, float w, float h) {
    d.text(ui.touch ? "TAP" : "ENTER", x + w - 24, y + h * .5f, 15, ui.index ? muted : ink, Mono, Right, 1);
}
void View::titleHint() {
    d.shadowText("PLAYER ONE", 94, 565, 13, aqua, Mono, Left, 1.4f);
    if (ui.touch) {
        d.shadowText(ui.swapped ? "Drag on the right to move" : "Drag on the left to move",
                     294, 675, 19, white, Bold);
        return;
    }
    d.shadowText("WASD / ARROWS   Move       SPACE   Dash", 70, 635, 15, white, Bold, Left, .3f);
}
void View::cardHint() {
    d.text("CHOOSE YOUR UPGRADE", 640, 620, 18, gold, Heavy, Center, 1.8f);
    if (ui.touch)
        return d.text("TAP A CARD TO EQUIP", 640, 662, 21, white, Bold, Center, 1);
    d.text("Click a card     /     Press 1, 2 or 3     /     Arrows + Enter", 640, 661, 15, white, Bold, Center, .45f);
}
void View::reportHint() {
    if (ui.touch) {
        pad(d, replayPad, "PLAY AGAIN");
        pad(d, titlePad, "TITLE SCREEN");
    } else {
        key(d, 80, 647, "ENTER", "Play again", 55);
        key(d, 258, 647, "T", "Title screen", 25);
    }
    if (game.profile.nextMoon())
        d.text("NEXT   /   BLOOD MOON", 1200, 647, 21, 0xff7691, Heavy, Right, 1.48f);
}
void View::libraryHint() {
    if (ui.touch) {
        pad(d, backPad, "BACK");
        d.text("Tap an entry to inspect", 283, 661, 19, white);
    } else {
        key(d, 63, 664, "ARROWS", "Inspect", 74);
        key(d, 253, 664, "ESC", "Back", 40);
    }
}
void View::playSetting() {
    if (ui.touch)
        settingRow(4, "Move stick", ui.swapped ? "RIGHT" : "LEFT");
    else
        settingRow(4, "Pause on focus loss", ui.focusPause ? "ON" : "OFF");
}
void View::soundSetting() {
    settingRow(2, ui.touch ? "Music and effects" : "Sound effects", ui.muted ? "OFF" : "ON");
}
const char* View::playLabel() const { return "PLAYER 1"; }
const char* View::selectedLabel() const { return ui.touch ? "TAP TO EQUIP" : "ENTER TO EQUIP"; }
const char* View::modeLabel() const { return "AUDIO"; }
