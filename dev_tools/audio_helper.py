#!/usr/bin/env python3

WVTBL_START_ADDR = 0x001e
WVTBL_CHANNEL_SIZE = 5
FM_START_ADDR = 0x0032
FM_CHANNEL_SIZE = 14
SAMPLE_RATE = 48000.0


def read_num(min_val: int, max_val: int, input_str: str, is_int: bool):
    while True:
        raw = input(input_str).strip()
        try:
            num = int(raw, 0) if is_int else float(raw)
        except ValueError:
            print(f"invalid input, must be {min_val} to {max_val}")
            continue
        if num < min_val or num > max_val:
            print(f"invalid input, must be {min_val} to {max_val}")
            continue
        return num


def read_choice(valid: tuple[str, ...], prompt: str, retry: str):
    while True:
        choice = input(prompt).strip().lower()
        if choice in valid:
            return choice
        print(retry)


def asm_word(addr: int, word: int):
    hi = (word >> 8) & 0xFF
    lo = word & 0xFF
    lines = ["CLR A"]
    if hi:
        lines.append(f"ADDI 0x{hi:02x}")
        lines.append("SHL 8")
    if lo:
        lines.append(f"ADDI 0x{lo:02x}")
    lines.append(f"ST 0x{addr:04x}")
    return "\n".join(lines)


def print_word(label: str, addr: int, word: int):
    print(f"\n; {label} @ 0x{addr:04x} = 0x{word:04x}")
    print(asm_word(addr, word))


def curve_time_seconds(uncurved: int, maximum: int):
    # matches curve_time() in audio.cpp: 50 * 1920^(x/max) samples at 48 kHz
    samples = 50.0 * (1920.0 ** (uncurved / maximum))
    return max(1, round(samples)) / SAMPLE_RATE


def print_timing_table():
    def section(title: str, maximum: int):
        print(f"\n{title}")
        entries = [
            f"{val:>2} = {curve_time_seconds(val, maximum):.4f}s"
            for val in range(maximum + 1)
        ]
        per_row = 4
        for i in range(0, len(entries), per_row):
            print("  " + "    ".join(entries[i : i + per_row]))

    section("attack/decay (0-31) time in seconds:", 31)
    section("release (0-15) time in seconds:", 15)
    print()


def do_fm():
    channel = read_num(0, 3, "fm channel (0-3): ", True)

    base = FM_START_ADDR + FM_CHANNEL_SIZE * channel

    choice = read_choice(
        ("o", "c"),
        "generate an (o)perator or channel (c)ontrol? (o/c): ",
        "please choose (o)perator or (c)ontrol",
    )

    if choice == "o":
        op = read_num(1, 4, "operator (1-4): ", True)
        op_base = base + 3 * (op - 1)

        mult = read_num(
            0, 15, "frequency multiplier (0 = 0.5, 1-15 are normal): ", True
        )
        detune = read_num(-4, 3, "detune (-4 to 3): ", True)
        volume = read_num(0, 127, "operator volume (0-127): ", True)
        key_on = read_num(0, 1, "key on? (0/1): ", True)
        print_timing_table()
        atk = read_num(0, 31, "attack (0-31): ", True)
        dec = read_num(0, 31, "decay (0-31): ", True)
        sst = read_num(0, 15, "sustain (0-15): ", True)
        rls = read_num(0, 15, "release (0-15): ", True)
        feedback = 0
        if op == 4:
            feedback = read_num(0, 7, "feedback (0-7): ", True)

        w1 = (
            (mult << 12)
            | ((detune + 4) << 9)
            | (volume << 2)
            | (key_on << 1)
        )
        w2 = (atk << 11) | (dec << 6)
        w3 = (sst << 12) | (rls << 8) | (feedback << 5)

        mult_display = 0.5 if mult == 0 else mult
        print(f"\n; fm channel {channel}, operator {op}:")
        print(
            f";   mult = {mult_display} (raw {mult}), detune = {detune} "
            f"(raw {detune + 4}), volume = {volume}/127, key_on = {key_on}"
        )
        print(
            f";   attack = {atk}, decay = {dec}, sustain = {sst}/15, "
            f"release = {rls}, feedback = {feedback}"
        )
        print(
            f";   times: attack = {curve_time_seconds(atk, 31):.4f}s "
            f"decay = {curve_time_seconds(dec, 31):.4f}s "
            f"release = {curve_time_seconds(rls, 15):.4f}s"
        )
        print_word("word 1", op_base, w1)
        print_word("word 2", op_base + 1, w2)
        print_word("word 3", op_base + 2, w3)
    else:
        midi = read_num(
            0, 16383 / 128, "MIDI note (e.g. 69 = A4, decimals ok): ", False
        )
        alg = read_num(0, 7, "algorithm (0-7): ", True)
        volume = read_num(0, 15, "channel volume (0-15): ", True)

        raw_freq = round(midi * 128)
        w1 = raw_freq << 2
        w2 = (alg << 13) | (volume << 9)
        hz = 440.0 * (2.0 ** ((midi - 69.0) / 12.0))

        print(f"\n; fm channel {channel} control:")
        print(
            f";   MIDI = {midi} (raw freq {raw_freq}, ~{hz:.2f} hz), "
            f"algorithm = {alg}, channel volume = {volume}/15"
        )
        print_word("word 1", base + 12, w1)
        print_word("word 2", base + 13, w2)


def do_wavetable():
    channel = read_num(0, 3, "wavetable channel (0-3): ", True)
    base = WVTBL_START_ADDR + WVTBL_CHANNEL_SIZE * channel

    choice = read_choice(
        ("c", "w"),
        "generate wavetable (c)ontrol or wavetable (w)ave? (c/w): ",
        "please enter c or w",
    )

    if choice == "c":
        midi = read_num(
            0, 255 / 2, "MIDI note (half-step resolution, decimals ok): ", False
        )
        volume = read_num(0, 63, "volume (0-63): ", True)
        noise = read_num(0, 1, "noise? (0/1): ", True)
        smooth = read_num(0, 1, "smooth interpolation? (0/1): ", True)

        raw_freq = round(midi * 2)
        w = (
            (raw_freq << 8)
            | (volume << 2)
            | (noise << 1)
            | smooth
        )

        hz = 440.0 * (2.0 ** ((midi - 69.0) / 12.0))
        print(f"\n; wavetable control (channel {channel}):")
        print(
            f";   MIDI = {midi} (raw freq {raw_freq}, ~{hz:.2f} hz), "
            f"volume = {volume}/63, noise = {noise}, smooth = {smooth}"
        )
        print_word("wavetable control", base + 4, w)
    else:
        samples = [
            read_num(
                0,
                15,
                f"wavetable wave sample {i + 1}/16 (0 to 15): ",
                True,
            )
            for i in range(16)
        ]
        print(f"\n; wavetable wave (channel {channel}):")
        print(
            "; wave: "
            + " ".join(str(s) for s in samples)
        )
        for word_index in range(4):
            s = samples[4 * word_index : 4 * word_index + 4]
            w = (s[0] << 12) | (s[1] << 8) | (s[2] << 4) | s[3]
            print_word(f"wavetable wave word {word_index}", base + word_index, w)


def main():
    print("audio helper: compile audio choices to assembly")

    while True:
        mode = read_choice(
            ("w", "f", "q"),
            "wavetable (w), fm (f), or quit (q)? (w/f/q): ",
            "please choose w, f, or q",
        )
        if mode == "q":
            return
        if mode == "w":
            do_wavetable()
        else:
            do_fm()


if __name__ == "__main__":
    main()
