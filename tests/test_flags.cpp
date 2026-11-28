#include "flags.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdio.h>

template <uint16_t Count> void exercise() {
    FlagSet<Count> flags{};
    static_assert(sizeof(flags) == (Count / 8 + (Count % 8 != 0)), "exact bitset size");
    for(uint16_t i = 0; i < Count; ++i) {
        assert(!flags.get_flag(i));
        flags.set_flag(i);
        assert(flags.get_flag(i));
    }
    for(uint16_t i = 0; i < Count; ++i) {
        flags.toggle_flag(i);
        assert(!flags.get_flag(i));
        flags.toggle_flag(i);
        flags.clear_flag(i);
        assert(!flags.get_flag(i));
    }
    flags.set_flag(Count);
    flags.toggle_flag(65535);
    flags.clear_flag(Count);
    assert(!flags.get_flag(Count) && !flags.get_flag(65535));
    for(uint8_t byte : flags.bytes)
        assert(byte == 0);
}

// Runs of bits and whole bytes agree with a reference array bit for bit, at every position,
// including runs and bytes that reach past the end of the set.
template <uint16_t Count> void exercise_runs() {
    FlagSet<Count> set{};
    static_assert(sizeof(set) == (Count / 8 + (Count % 8 != 0)), "exact bitset size");
    bool expected[Count] = {};
    auto matches = [&] {
        for(uint16_t i = 0; i < Count; ++i)
            assert(set.get_flag(i) == expected[i]);
        // Storage past the last bit stays clear.
        if(Count % 8)
            assert(!(set.bytes[Count / 8] >> (Count % 8)));
    };
    auto put = [&](uint16_t i, bool value) {
        if(i < Count)
            expected[i] = value;
    };
    uint16_t pattern = 0xB5C3;
    for(uint16_t first = 0; first < Count + 2; ++first) {
        for(uint8_t width = 0; width <= 18; ++width) {
            pattern = (uint16_t)(pattern * 25173u + 13849u);
            uint8_t const run = width < 16 ? width : 16;

            set.write_bits(first, width, pattern);
            for(uint8_t i = 0; i < run; ++i)
                put((uint16_t)(first + i), (pattern >> i) & 1);
            matches();
            uint16_t read = 0;
            for(uint8_t i = 0; i < run; ++i)
                if(first + i < Count && expected[first + i])
                    read = (uint16_t)(read | 1u << i);
            assert(set.read_bits(first, width) == read);

            set.toggle_bits(first, pattern);
            for(uint8_t i = 0; i < 16; ++i)
                if((pattern >> i) & 1 && first + i < Count)
                    expected[first + i] = !expected[first + i];
            matches();

            set.write_flag(first, width & 1);
            put(first, width & 1);
            matches();
        }
    }
    for(uint16_t index = 0; index < Count / 8 + 2; ++index) {
        pattern = (uint16_t)(pattern * 25173u + 13849u);
        uint8_t const value = (uint8_t)(pattern >> 8);
        set.write_byte(index, value);
        for(uint8_t i = 0; i < 8; ++i)
            put((uint16_t)(index * 8 + i), (value >> i) & 1);
        matches();
        uint8_t read = 0;
        for(uint8_t i = 0; i < 8; ++i)
            if(index * 8 + i < Count && expected[index * 8 + i])
                read = (uint8_t)(read | 1u << i);
        assert(set.read_byte(index) == read);
    }
    set.reset();
    for(uint8_t byte : set.bytes)
        assert(byte == 0);
}

int main() {
    exercise_runs<9>();
    exercise_runs<64>();
    exercise_runs<67>();
    exercise<4>();
    exercise<16>();
    exercise<37>();
    exercise<257>();
    puts("PASS flag bitsets: exact storage, every bit, byte boundaries and invalid indices; "
         "bit runs and bytes match a reference");
}
