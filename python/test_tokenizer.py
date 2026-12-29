
from pathlib import Path

from tokenizers import ByteLevelBPETokenizer


CORPUS_PATH = Path("model/data/ts.txt")
TOKENIZER_DIR = Path("model/tokenizer")


def main():
    tokenizer = ByteLevelBPETokenizer(
        str(TOKENIZER_DIR / "vocab.json"),
        str(TOKENIZER_DIR / "merges.txt"),
        add_prefix_space=False,
    )

    original = CORPUS_PATH.read_bytes()
    text = original.decode("utf-8")

    encoded = tokenizer.encode(text)
    decoded = tokenizer.decode(encoded.ids)
    recovered = decoded.encode("utf-8")

    print(f"Original bytes:  {len(original):,}")
    print(f"Token count:     {len(encoded.ids):,}")
    print(f"Recovered bytes: {len(recovered):,}")

    assert recovered == original, "Round-trip mismatch!"

    print("PASS: exact byte-for-byte round trip")


if __name__ == "__main__":
    main()
