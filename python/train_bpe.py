
# Trains a byte-level BPE transformer language model.
# Uses the existing TinyShakespeare corpus and chronological 90/10 split.
# Uses fresh model weights and a fresh AdamW optimizer.
# Saves to a distinct experiment checkpoint.

import torch
import torch.nn.functional as F
from pathlib import Path

from model import TinyTransformer
from tokenizer import BPETokenizer


SEED = 42
torch.manual_seed(SEED)
torch.use_deterministic_algorithms(False)

# Training configuration.
BATCH_SIZE = 32
BLOCK_SIZE = 512
MAX_STEPS = 1000
EVAL_INTERVAL = 200
LEARNING_RATE = 0.001

device = "cpu"

# Load the existing BPE tokenizer.
tokenizer = BPETokenizer()
VOCAB_SIZE = tokenizer.vocab_size()

print(f"Vocabulary size: {VOCAB_SIZE:,}")

# Load corpus and make the same chronological 90/10 split.
corpus_path = Path("model/data/ts.txt")
data = corpus_path.read_bytes()

split = int(len(data) * 0.90)

train_text = data[:split].decode("utf-8")
val_text = data[split:].decode("utf-8")

# Convert text to BPE token IDs.
train_data = torch.tensor(
    tokenizer.encode(train_text),
    dtype=torch.long
)

val_data = torch.tensor(
    tokenizer.encode(val_text),
    dtype=torch.long
)

print(f"Corpus bytes:       {len(data):,}")
print(f"Training tokens:    {len(train_data):,}")
print(f"Validation tokens:  {len(val_data):,}")

def get_batch(source):
    ix = torch.randint(
        len(source) - BLOCK_SIZE - 1,
        (BATCH_SIZE,)
    )

    x = torch.stack([
        source[i:i + BLOCK_SIZE] for i in ix
    ])

    y = torch.stack([
        source[i + 1:i + BLOCK_SIZE + 1] for i in ix
    ])

    return x.to(device), y.to(device)


# Initialize a fresh model.
model = TinyTransformer(
    vocab_size=VOCAB_SIZE,
    max_seq_len=BLOCK_SIZE
).to(device)

print("Initialized new BPE model with fresh weights")
print(f"Parameters: {sum(p.numel() for p in model.parameters()):,}")

optimizer = torch.optim.AdamW(
    model.parameters(),
    lr=LEARNING_RATE
)


@torch.no_grad()
def estimate_loss():
    model.eval()
    results = {}

    for name, source in [
        ("train", train_data),
        ("val", val_data)
    ]:
        losses = torch.zeros(20)

        for k in range(20):
            x, y = get_batch(source)
            logits = model(x)

            loss = F.cross_entropy(
                logits.reshape(-1, VOCAB_SIZE),
                y.reshape(-1)
            )

            losses[k] = loss.item()

        results[name] = losses.mean().item()

    model.train()
    return results


model.train()

for step in range(MAX_STEPS):
    if step % EVAL_INTERVAL == 0:
        losses = estimate_loss()
        print(
            f"step {step:4d}: "
            f"train loss {losses['train']:.4f}, "
            f"val loss {losses['val']:.4f}"
        )

    x, y = get_batch(train_data)
    logits = model(x)

    loss = F.cross_entropy(
        logits.reshape(-1, VOCAB_SIZE),
        y.reshape(-1)
    )

    optimizer.zero_grad(set_to_none=True)
    loss.backward()
    optimizer.step()


losses = estimate_loss()

print(
    f"final: train loss {losses['train']:.4f}, "
    f"val loss {losses['val']:.4f}"
)

checkpoint_path = Path("model/ts-bpe.pt")
torch.save(model.state_dict(), checkpoint_path)

print(f"Saved: {checkpoint_path}")
