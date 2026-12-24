#!/usr/bin/env python3
"""Usage: crash_to_test.py FILE. Prints a Unity test that gives the bytes of FILE to frame_decode."""
import sys

data = open(sys.argv[1], "rb").read()
rows = "".join("        " + " ".join(f"0x{b:02X}," for b in data[i:i + 8]) + "\n"
               for i in range(0, len(data), 8))
print(f"""void test_fuzzer_crash(void)
{{
    static const uint8_t crash[{len(data)}] = {{
{rows}    }};
    uint8_t got[FRAME_MAX_PAYLOAD];
    size_t got_len = 0;
    TEST_ASSERT_EQUAL_INT(FRAME_ERR_LENGTH,
                          frame_decode(crash, sizeof crash, got, sizeof got, &got_len));
}}""")
