
from pathlib import Path

from tokenizers import ByteLevelBPETokenizer


class BPETokenizer:
    def __init__(self, tokenizer_dir="model/tokenizer"):
        tokenizer_dir = Path(tokenizer_dir)

        vocab_file = tokenizer_dir / "vocab.json"
        merges_file = tokenizer_dir / "merges.txt"

        if not vocab_file.is_file():
            raise FileNotFoundError(vocab_file)

        if not merges_file.is_file():
            raise FileNotFoundError(merges_file)

        self.tokenizer = ByteLevelBPETokenizer(
            str(vocab_file),
            str(merges_file),
            add_prefix_space=False,
        )

    def encode(self, text):
        """Encode text into a list of token IDs."""
        return self.tokenizer.encode(text).ids

    def decode(self, token_ids):
        """Decode token IDs into text."""
        return self.tokenizer.decode(token_ids)

    def vocab_size(self):
        """Return the vocabulary size."""
        return self.tokenizer.get_vocab_size()
