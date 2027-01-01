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
        "can't we'll they're",
        "Hello123world",
        "café",
        "中文",
        "😀",
    ]

    hf = tokenizer.tokenizer

    print(f"Vocabulary size: {tokenizer.vocab_size()}")

    for text in samples:
        print(f"\nInput: {text!r}")

        segments = hf.pre_tokenizer.pre_tokenize_str(text)

        for segment, offsets in segments:
            tokens = hf.model.tokenize(segment)
            token_strings = [token.value for token in tokens]
            token_ids = [token.id for token in tokens]

            print(f"  Segment: {segment!r}")
            print(f"  Tokens:  {token_strings}")
            print(f"  IDs:     {token_ids}")


if __name__ == "__main__":
    main()