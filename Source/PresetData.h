#pragma once
#include <array>

inline constexpr std::array<const char*,24> names {
    "Telefone antigo","8-bit","Underwater","Rádio vintage","Rádio da polícia","Cassete",
    "Box","Megaphone","Walkie-Talkie","Tremolo / Auto-Pan","Deep Voice / Monster","Chipmunk",
    "Robot / Vocoder","Slapback Delay","Wash Out / Riser","Reverse Reverb","Plate Reverb",
    "Guitar Amp","Phaser","Drum Crush","Stereo Chorus","Bass Resonance","Bit Glitch","Large Hall"
};
inline constexpr std::array<const char*,24> aliases {
    "Linha 1908","Pixel Dust","Abyss","Velvet Radio","Dispatch 77","Tape Memory",
    "Cabinet Room","Stage Horn","Field Link","Pulse Orbit","Abyss Voice","Glass Sprite",
    "Neon Choir","Echo Brick","Cloud Lift","Ghost Intake","Plate Noir","Amp Ember",
    "Phase Garden","Drum Forge","Chorus Haze","Sub Tunnel","Broken Circuit","Arena Air"
};
inline constexpr std::array<unsigned,24> colours {
    0xffbf70,0x8eeaff,0x55e4e9,0xffc887,0xff7776,0xffae73,0xe8b879,0xffe47c,
    0x8ee6a6,0xc6a2ff,0xed76bc,0xffd278,0x68f4d8,0xff9b61,0x80d6ff,0xa4a7ff,
    0xf4a9ff,0xffc16f,0x71f3e6,0xff727a,0x8ac5ff,0xb3f67c,0xe7ff78,0xffd09b
};
// 1 Lo-fi, 2 Voice, 3 Space, 4 Motion, 5 Dynamics.
inline constexpr std::array<int,24> groups {
    1,1,3,1,1,1,3,1,1,4,2,2,2,3,3,3,3,5,4,5,4,5,1,3
};
inline constexpr std::array<std::array<float,4>,24> defaults {{
    {{78,48,45,20}},{{82,64,62,32}},{{86,35,28,48}},{{76,50,48,22}},
    {{85,68,55,38}},{{72,48,60,40}},{{75,35,42,25}},{{82,72,65,20}},
    {{88,66,52,35}},{{80,18,65,72}},{{90,38,32,28}},{{90,25,80,72}},
    {{88,52,68,52}},{{35,18,65,36}},{{78,27,50,80}},{{77,24,62,65}},
    {{42,15,70,62}},{{80,68,54,25}},{{60,22,60,65}},{{65,72,56,28}},
    {{58,18,68,56}},{{70,44,33,32}},{{85,80,58,80}},{{55,20,58,85}}
}};
inline constexpr std::array<const char*,6> groupNames {
    "Todos","Lo-fi","Voz","Espaço","Movimento","Dinâmica"
};
