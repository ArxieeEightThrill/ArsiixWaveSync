#pragma once
#include <juce_graphics/juce_graphics.h>
#include <array>

// 10 tema warna bawaan: 2 warna background + 5 warna palet + 1 warna aksen
struct Theme
{
    const char* name;
    juce::uint32 bgTop, bgBottom;
    std::array<juce::uint32, 5> c;
    juce::uint32 accent;
};

inline const std::array<Theme, 10>& getThemes()
{
    static const std::array<Theme, 10> t {{
        { "Neon Night",   0xff0a0a1a, 0xff14052e, { 0xffff2bd6, 0xff8a5cff, 0xff22d3ff, 0xff2bffb0, 0xffe8ffff }, 0xffff2bd6 },
        { "Sunset Blaze", 0xff120308, 0xff2a0a12, { 0xffff3d00, 0xffff8f00, 0xffffd000, 0xffff4081, 0xffffe0b2 }, 0xffff8f00 },
        { "Ocean Deep",   0xff00101c, 0xff02283f, { 0xff00e5ff, 0xff2979ff, 0xff00bfa5, 0xff64ffda, 0xffe0f7ff }, 0xff00e5ff },
        { "Toxic Green",  0xff020a02, 0xff07200a, { 0xff76ff03, 0xffc6ff00, 0xff00e676, 0xff1de9b6, 0xfff4ffcf }, 0xff76ff03 },
        { "Candy Pop",    0xff1a0b2e, 0xff2d1458, { 0xffff6ec7, 0xffffd166, 0xff6ee7ff, 0xffb388ff, 0xffffffff }, 0xffff6ec7 },
        { "Ice Crystal",  0xff050d18, 0xff0e2236, { 0xffb3e5fc, 0xff81d4fa, 0xff4fc3f7, 0xffe1f5fe, 0xffffffff }, 0xff81d4fa },
        { "Fire & Ice",   0xff08080f, 0xff14101c, { 0xffff3b1f, 0xffff9100, 0xffffffff, 0xff40c4ff, 0xff2979ff }, 0xffff9100 },
        { "Monochrome",   0xff050505, 0xff141414, { 0xff8a8a8a, 0xffbdbdbd, 0xffeeeeee, 0xffffffff, 0xffd0d0d0 }, 0xffffffff },
        { "Vaporwave",    0xff16002b, 0xff2b0a4a, { 0xffff71ce, 0xff01cdfe, 0xff05ffa1, 0xffb967ff, 0xfffffb96 }, 0xffff71ce },
        { "Gold Royale",  0xff0b0805, 0xff1f1608, { 0xffffd700, 0xffffb300, 0xfffff1a8, 0xffc9a227, 0xffffffff }, 0xffffd700 },
    }};
    return t;
}
