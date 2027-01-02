# Changes of MesenCE-NFX
## 1.0.1, January 2027
- **Sound:** the polygon games (Vertex Duel, Headland Grand Prix, Cinder Gate, Lantern Lake) had gaps in the sound on slower computers, because one picture took too long. The models of NX-3D and NX-3DZ now need about half the time. Picture, sound and timing of the games are the same as before.
- **Linux:** the sound is handed over in smaller pieces, which leaves more reserve at the same latency. If a computer is still too slow for a moment, the sound fades out and in once instead of stuttering, and the program then keeps a little more sound in reserve.
- **Linux:** with an audio latency of 200 ms or more the sound stopped and started again and again. Cured.
- The browser player uses the same faster models. It now needs a browser from 2021 or newer (Safari: 2023).
- The program has the NFX logo as its icon; on Linux its windows show it too.
- Settings, saved games and save states of 1.0.0 stay valid.

## 1.0.0, January 2027
- First release: MesenCE with the six chips of the NFX NES Enhancement Chip Family, and a core for RetroArch.
