
from pathlib import Path

from tokenizers import ByteLevelBPETokenizer


CORPUS_PATH = Path("model/data/ts.txt")
TOKENIZER_DIR = Path("model/tokenizer")

VOCAB_SIZE = 1024
SPLIT_RATIO = 0.90


def main():
    data = CORPUS_PATH.read_bytes()

    split = int(len(data) * SPLIT_RATIO)
    train_data = data[:split]
    val_data = data[split:]

    TOKENIZER_DIR.mkdir(parents=True, exist_ok=True)

    # Train exclusively on the training partition.
    train_path = TOKENIZER_DIR / "training_corpus.tmp"
    train_path.write_bytes(train_data)

    tokenizer = ByteLevelBPETokenizer(
        add_prefix_space=False
    )

    tokenizer.train(
        files=[str(train_path)],
        vocab_size=VOCAB_SIZE,
        min_frequency=2,
        special_tokens=[],
    )

    tokenizer.save_model(str(TOKENIZER_DIR))

    # Remove temporary training corpus.
    train_path.unlink()

    # Measure both partitions.
    train_ids = tokenizer.encode(train_data.decode("utf-8")).ids
    val_ids = tokenizer.encode(val_data.decode("utf-8")).ids

    print(f"Corpus bytes:       {len(data):,}")
    print(f"Training bytes:     {len(train_data):,}")
    print(f"Validation bytes:   {len(val_data):,}")
    print(f"Vocabulary size:    {tokenizer.get_vocab_size():,}")
    print()
    print(f"Training tokens:    {len(train_ids):,}")
    print(f"Validation tokens:  {len(val_ids):,}")
    print(
        f"Training bytes/token: "
        f"{len(train_data) / len(train_ids):.3f}"
    )
    print(
        f"Validation bytes/token: "
        f"{len(val_data) / len(val_ids):.3f}"
    )


if __name__ == "__main__":
    main()
