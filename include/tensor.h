
#ifndef TENSOR_H
#define TENSOR_H

void matmul(
    const float *A,
    const float *B,
    float *C,
    int M,
    int N,
    int K
);

void matvec(
    const float *A,
    const float *x,
    float *y,
    int M,
    int N
);

void vec_add(
    const float *a,
    const float *b,
    float *out,
    int n
);

void vec_scale(
    float *a,
    float scale,
    int n
);

void softmax(
    const float *input,
    float *output,
    int n
);

void linear(
    const float *X,
    const float *W,
    const float *bias,
    float *Y,
    int seq_len,
    int in_dim,
    int out_dim
);

#endif

void layer_norm(
    const float *input,
    const float *gamma,
    const float *beta,
    float *output,
    int seq_len,
    int embed_dim
);

void gelu(
    float *input, 
    int n
);

void residual_add(
    const float *input,
    const float *transformed,
    float *output,
    int n
);