// SPDX-License-Identifier: MPL-2.0
void View::launchBadge(float x, float y, float w, float h) {
    d.text("ENTER", x + w - 24, y + h * .5f, 15, ui.index ? muted : ink, Mono, Right, 1);
}
void View::titleHint() {
    d.shadowText("PLAYER ONE", 94, 565, 13, aqua, Mono, Left, 1.4f);
    d.shadowText("WASD / ARROWS   Move       SPACE   Dash", 70, 635, 15, white, Bold, Left, .3f);
}
void View::cardHint() {
    d.text("CHOOSE YOUR UPGRADE", 640, 620, 18, gold, Heavy, Center, 1.8f);
    d.text("Click a card     /     Press 1, 2 or 3     /     Arrows + Enter", 640, 661, 15, white, Bold, Center, .45f);
}
void View::reportHint() {
    key(d, 80, 647, "ENTER", "Play again", 55);
    key(d, 258, 647, "T", "Title screen", 25);
    if (game.profile.nextMoon())
        d.text("NEXT   /   BLOOD MOON", 1200, 647, 21, 0xff7691, Heavy, Right, 1.48f);
}
void View::libraryHint() {}
void View::playSetting() {
    settingRow(4, "Pause on focus loss", ui.focusPause ? "ON" : "OFF");
}
void View::soundSetting() {
    settingRow(2, "Sound effects", ui.muted ? "OFF" : "ON");
}
const char* View::playLabel() const { return "PLAYER 1"; }
const char* View::selectedLabel() const { return "ENTER TO EQUIP"; }
const char* View::modeLabel() const { return "AUDIO"; }
