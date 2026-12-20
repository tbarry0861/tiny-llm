# tiny-llm processing stack

Objective is a working, dependable little LLM inference engine.

# Tiny-LLM: Model Training and Deployment Workflow

**Status:** December 18, 2026

## 1. Overview

The project now has two cooperating components:

- **Python / PyTorch:** Model definition, training, checkpoint storage, and model export.
- **C inference engine:** Loads the exported TTM1 model and performs inference.

The Python implementation provides the training capability. The C implementation provides the application-level inference capability.

Both implementations share the same transformer architecture, parameter layout, and numerical behavior.

## 2. Model architecture

The current model is a small byte-level causal transformer.

| Parameter | Value |
|---|---:|
| Vocabulary | 256 bytes |
| Context length | 64 |
| Embedding dimension | 64 |
| Attention heads | 4 |
| Feed-forward dimension | 256 |
| Transformer layers | 2 |
| Total parameters | 136,704 |

The model predicts the next byte in a sequence. It uses learned token and positional embeddings, causal self-attention, feed-forward layers, normalization, and a final vocabulary projection.

## 3. Tools and responsibilities

| File | Responsibility |
|---|---|
| `python/model.py` | PyTorch transformer architecture |
| `python/train.py` | Training loop, loss evaluation, checkpoint saving and resumption |
| `python/export.py` | Serializes model weights into TTM1 format |
| `python/test_equivalence.py` | Compares PyTorch and C inference logits |
| `src/model_loader.c` | C-side model loading |
| `src/inference.c` | C-side next-token inference |
| `include/model.h` | C model structure and dimensions |
| `tests/test_python_model_loader.c` | Tests loading a Python-generated model |
| `tests/test_python_inference.c` | Exercises C inference using a Python-generated model |

## 4. Training workflow

**Training corpus:** Tiny Shakespeare

Location:

`model/data/tinyshakespeare.txt`

The corpus contains approximately 1.1 MB of text and is treated as raw bytes. No separate tokenizer is required because each byte is already represented by an integer in the 0–255 vocabulary.

The training process:

1. Reads the corpus.
2. Splits it chronologically into 90% training and 10% validation data.
3. Extracts batches of 64-byte input sequences.
4. Uses the corresponding next-byte sequences as targets.
5. Calculates cross-entropy loss.
6. Updates model parameters using AdamW.
7. Evaluates training and validation loss.
8. Saves the trained weights.

Run from the repository root:

```bash
python python/train.py
```

Checkpoint:

`model/tinyshakespeare.pt`

The checkpoint contains the PyTorch model's state dictionary.

### Initial training result

| Step | Training loss | Validation loss |
|---:|---:|---:|
| 0 | 5.5592 | 5.5569 |
| 100 | 2.6770 | 2.6815 |
| 200 | 2.4993 | 2.5029 |
| 300 | 2.3807 | 2.3855 |

The initial results demonstrated substantial learning, with training and validation loss remaining close.

## 5. Model export workflow

The exporter converts the trained PyTorch parameters into the binary TTM1 format.

The export process:

1. Instantiates `TinyTransformer`.
2. Loads `model/tinyshakespeare.pt`.
3. Calls `export_model()` from `python/export.py`.
4. Serializes the model header and FP32 parameter payload.
5. Writes the TTM1 file.

Output:

`model/tinyshakespeare.ttm`

The exporter uses the parameter ordering expected by the C loader.

### TTM1 file structure

The file consists of:

- 4-byte magic identifier: `TTM1`
- 32-byte header containing version, header size, and model dimensions
- FP32 little-endian parameter payload

Expected file size:

| Component | Size |
|---|---:|
| Header | 36 bytes |
| Parameter payload | 546,816 bytes |
| Total | 546,852 bytes |

The exported file's header has been inspected and verified.

## 6. C inference workflow

The C inference engine consumes the exported TTM1 file.

The deployment sequence is:

1. Load the TTM1 file using the C model loader.
2. Validate its header and dimensions.
3. Allocate and populate model parameters.
4. Supply a byte-level prompt.
5. Execute transformer inference.
6. Obtain the next-token logits.
7. Select or sample the next byte.

The C engine does not need PyTorch or the Python training environment at inference time.

## 7. Verification strategy

There are three distinct levels of verification.

**A. Model loading**

`tests/test_python_model_loader.c`

Confirms that the C loader accepts a Python-generated TTM1 model and reads the expected dimensions.

**B. Numerical equivalence**

`python/test_equivalence.py`

Compares the 256 output logits from PyTorch and C inference for identical prompts.

The earlier random-weight equivalence tests passed across seven prompt lengths, including the full 64-byte context, with maximum errors around 9 × 10⁻⁸.

**C. Trained-model equivalence**

The remaining deployment verification is to run the same comparison using:

- PyTorch checkpoint: `model/tinyshakespeare.pt`
- Exported model: `model/tinyshakespeare.ttm`

This confirms that the trained parameters, rather than merely the original random parameters, survive export and C loading without numerical discrepancies.

## 8. Current project artifacts

```text
tiny-llm/
│
├── python/
│   ├── model.py
│   ├── train.py
│   ├── export.py
│   └── test_equivalence.py
│
├── model/
│   ├── data/
│   │   └── tinyshakespeare.txt
│   ├── tinyshakespeare.pt
│   └── tinyshakespeare.ttm
│
├── src/
│   ├── model_loader.c
│   ├── inference.c
│   └── ...
│
├── include/
│   └── model.h
│
└── tests/
    ├── test_python_model_loader.c
    ├── test_python_inference.c
    └── ...
```

## 9. Development boundary

The current architecture deliberately separates training from inference:

- Python is responsible for model development and training.
- TTM1 is the interchange format.
- C is responsible for production inference.

The existing C inference engine remains the deployment target. No kernel-specific or freestanding integration is required for this phase.

**The immediate next milestone is trained-model numerical equivalence, followed by evaluating the quality of text generated by the exported model through C inference.**

Basic lifecycle for developing simple model to work with:

    1. Create — define the transformer architecture.

        Our simple model has:
            - 256 possible byte values.
            - 64-byte context window.
            - 64-dimensional embeddings.
            - 4 attention heads.
            - 2 transformer layers.
            - 136,704 trainable parameters.

    2. Train — teach it byte-level language patterns.
    3. Checkpoint — save the learned parameters.
    4. Export — convert the checkpoint into TTM1.
    5. Compare — verify Python and C produce equivalent logits.
    6. Generate — test the trained model's output.