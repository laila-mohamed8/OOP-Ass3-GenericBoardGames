#pragma once

// Game-over sounds. If win.wav / lose.wav exist next to the .exe they are
// played; otherwise the sound is generated in code.
namespace SoundFX {
    void playWin();   // party-popper pops with falling confetti
    void playLose();  // "wah wah wah waaaah"
    void stop();
}
