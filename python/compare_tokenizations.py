
from pathlib import Path

from tokenizer import BPETokenizer


CORPUS_PATH = Path("model/data/ts.txt")
SPLIT_RATIO = 0.90
CONTEXT_SIZE = 512


def report_partition(name, data, tokenizer):
    byte_tokens = len(data)
    text = data.decode("utf-8")
    bpe_tokens = len(tokenizer.encode(text))

    compression = byte_tokens / bpe_tokens
    byte_coverage = CONTEXT_SIZE
    bpe_coverage = CONTEXT_SIZE * compression

    print(f"{name}")
    print(f"  Source bytes:          {byte_tokens:>12,}")
    print(f"  Byte tokens:           {byte_tokens:>12,}")
    print(f"  BPE tokens:            {bpe_tokens:>12,}")
    print(f"  Compression:           {compression:>12.3f} bytes/token")
    print(f"  Token reduction:       {(1 - bpe_tokens / byte_tokens) * 100:>11.2f}%")
    print(f"  Byte context coverage: {byte_coverage:>12,.0f} bytes")
    print(f"  BPE context coverage:  {bpe_coverage:>12,.0f} bytes")
    print()


def main():
    data = CORPUS_PATH.read_bytes()
    split = int(len(data) * SPLIT_RATIO)

    train_data = data[:split]
    val_data = data[split:]

    tokenizer = BPETokenizer()

    print("BYTE vs BPE TOKENIZATION")
    print(f"Context size: {CONTEXT_SIZE} tokens")
    print(f"BPE vocabulary: {tokenizer.vocab_size():,}")
    print()

    report_partition("TRAINING PARTITION", train_data, tokenizer)
    report_partition("VALIDATION PARTITION", val_data, tokenizer)
    report_partition("FULL CORPUS", data, tokenizer)


if __name__ == "__main__":
    main()
