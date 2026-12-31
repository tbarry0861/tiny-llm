def bytes_to_unicode():
    """
    GPT-2 / Hugging Face ByteLevel byte-to-Unicode mapping.
    """
    byte_values = (
        list(range(ord("!"), ord("~") + 1))
        + list(range(ord("¡"), ord("¬") + 1))
        + list(range(ord("®"), ord("ÿ") + 1))
    )

    unicode_values = byte_values.copy()
    extra = 0

    for byte in range(256):
        if byte not in byte_values:
            byte_values.append(byte)
            unicode_values.append(256 + extra)
            extra += 1

    return dict(zip(byte_values, unicode_values))


def main():
    mapping = bytes_to_unicode()

    print(f"Mapping entries: {len(mapping)}")

    for byte in range(256):
        codepoint = mapping[byte]
        character = chr(codepoint)

        print(
            f"0x{byte:02X} -> "
            f"U+{codepoint:04X} -> "
            f"{character}"
        )


if __name__ == "__main__":
    main()