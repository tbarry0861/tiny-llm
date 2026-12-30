# Load the existing 1,024-token tokenizer.
# Encode a handful of representative strings.
# Print each input, token IDs, and decoded text.
# Verify exact round-trip equality.

from tokenizer import BPETokenizer


def main():
    tokenizer = BPETokenizer()

    samples = [
        "Hello, Transformer!",
        "Romeo, oh Romeo, wherefore art thou?",
        "  leading and trailing spaces  ",
        "To be, or not to be.",
        "HELLO hello HeLLo",
        "Line one.\nLine two.\n",
        "12345 -- punctuation?!",
        "caf\u00e9",
        "\u4e2d\u6587",
        "\xf0\x9f\x98\x80",
    ]

    print(f"Vocabulary size: {tokenizer.vocab_size()}")

    for text in samples:
        token_ids = tokenizer.encode(text)
        decoded = tokenizer.decode(token_ids)

        print("\nInput:   ", repr(text))
        print("IDs:     ", token_ids)
        print("Decoded: ", repr(decoded))

        if decoded != text:
            raise RuntimeError("BPE round-trip failed")

    print("\nBPE REFERENCE PASS")


if __name__ == "__main__":
    main()
