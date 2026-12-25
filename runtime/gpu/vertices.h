#ifndef HT_GPU_VERTICES_H
#define HT_GPU_VERTICES_H

#include <SDL3/SDL_gpu.h>

#include "nv2a_backend.h"
#include "pipelines.h"

typedef struct {
    uint32_t vertex_offset, index_offset, index_count;
    int wide;                   /* 32-bit indices */
} VertexRange;

/* Copies a batch's vertices and indices to the card and fills the vertex part of the pipeline. 0
 * when there is nothing to draw. May flush; after it nothing else may until the draw is recorded. */
int vertices_write(const Nv2aRawBatch *batch, uint32_t inputs, PipelineState *state,
                   VertexRange *range);

#endif
