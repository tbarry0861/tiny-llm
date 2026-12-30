from tokenizer import BPETokenizer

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
    "caf\u00e9",
    "\u4e2d\u6587",
    "\xf0\x9f\x98\x80",
]

for text in samples:
    print("\nInput:", repr(text))

    pieces = tokenizer.tokenizer.pre_tokenizer.pre_tokenize_str(text)

    for piece, offsets in pieces:
        print(f"  {piece!r}  offsets={offsets}")