from tokenizer import BPETokenizer


SAMPLES = [
    # Whitespace
    " ",
    "\t",
    "\t\t",
    "\r\n",
    "\n\n",
    " alpha\tbeta  gamma ",
    "first\r\nsecond\nthird",

    # Punctuation
    "\"quoted text\"",
    "'single quotes'",
    "([{<text> }])",
    "!!! ??? ... ---",
    "$12.50, €9.99, £3",
    "a/b\\c",

    # Boundaries
    "",
    "a",
    "A",
    "0",
    ".",

    # Unicode
    "e\u0301",          # e + combining acute
    "é",                # precomposed
    "Καλημέρα",
    "Привет",
    "こんにちは",
    "مرحبا",
    "hello 世界 😀",

    # Numbers
    "-123",
    "+45.67",
    "2027-01-01",
    "3.1415926535",
    "abc123XYZ",
    "1,000,000",

    # Contractions
    "I'm you're we've they'll",
    "DON'T CAN'T WON'T",
    "rock’n’roll",      # curly apostrophes
]


def main():
    tokenizer = BPETokenizer()

    print(f"Vocabulary size: {tokenizer.vocab_size()}")
    print(f"Fixtures: {len(SAMPLES)}")

    failures = 0

    for index, text in enumerate(SAMPLES, 1):
        ids = tokenizer.encode(text)
        decoded = tokenizer.decode(ids)

        passed = decoded == text

        if not passed:
            failures += 1

        print(f"\nFIXTURE {index}: {'PASS' if passed else 'FAIL'}")
        print(f"Input: {text!r}")
        print(f"IDs: {ids}")
        print(f"Decoded: {decoded!r}")

    print(f"\nRESULTS: {len(SAMPLES) - failures} passed, {failures} failed")

    if failures:
        raise SystemExit(1)


if __name__ == "__main__":
    main()
