#ifndef MESHOPTIMIZER_H
#define MESHOPTIMIZER_H

/*
 * meshoptimizer - version 0.20
 *
 * Copyright (C) 2016-2023, Arseny Kapoulkine
 *
 * This library is distributed under the MIT License.
 * See notice at the end of this file.
 */

#ifdef __cplusplus
extern "C" {
#endif

/*
 * API version
 *
 * The API version is a single number that is incremented every time the API changes.
 * This can be used to check for compatibility between the library and the application.
 *
 * Note that this library follows semantic versioning, and as such, the API version
 * is not guaranteed to be stable between major versions.
 *
 * The current API version is 20.
 */
#define MESHOPTIMIZER_API_VERSION 20

/*
 * Experimental APIs
 *
 * This library contains some experimental APIs that are not yet stable.
 * These APIs are marked with MESHOPTIMIZER_EXPERIMENTAL and may change in the future.
 * To use these APIs, you must define MESHOPTIMIZER_EXPERIMENTAL before including this header.
 */
#ifdef MESHOPTIMIZER_EXPERIMENTAL
#define MESHOPTIMIZER_EXPERIMENTAL_API
#else
#define MESHOPTIMIZER_EXPERIMENTAL_API static
#endif

#include <stddef.h>

/*
 * Allocation callbacks
 *
 * These callbacks are used for all memory allocation requests.
 * It's recommended to set them to custom callbacks in production builds to track memory usage.
 *
 * If the callbacks are not set, the library will use malloc/free.
 */
void meshopt_setAllocator(void* (*allocate)(size_t), void (*deallocate)(void*));

/*
 * Vertex attribute format
 *
 * This enum is used to specify the format of a single vertex attribute.
 */
enum meshopt_AttributeFormat
{
	meshopt_AttributeFormat_Float1,
	meshopt_AttributeFormat_Float2,
	meshopt_AttributeFormat_Float3,
	meshopt_AttributeFormat_Float4,
	meshopt_AttributeFormat_UByte4,
	meshopt_AttributeFormat_UByte4_Norm,
};

/*
 * Vertex attribute
 *
 * This struct is used to describe a single vertex attribute.
 * It's used for attribute-aware simplification and other experimental APIs.
 */
struct meshopt_VertexAttribute
{
	const char* name;
	size_t offset;
	size_t stride;
	enum meshopt_AttributeFormat format;
};

/*
 * Vertex buffer layout
 *
 * This struct is used to describe the layout of a single vertex buffer.
 * It's used for attribute-aware simplification and other experimental APIs.
 */
struct meshopt_VertexBufferLayout
{
	const struct meshopt_VertexAttribute* attributes;
	size_t attribute_count;
	size_t stride;
};

/*
 * Index buffer read/write
 *
 * These functions can be used to read and write indices from an index buffer.
 * They are useful for working with index buffers that have a non-trivial stride.
 */
unsigned int meshopt_readIndex(const void* buffer, size_t index);
void meshopt_writeIndex(void* buffer, size_t index, unsigned int value);

/*
 * Vertex fetch
 *
 * This function can be used to fetch a single vertex from a vertex buffer.
 * It's useful for working with vertex buffers that have a non-trivial layout.
 */
void meshopt_fetchVertex(void* destination, const void* vertex_buffer, size_t vertex_index, const struct meshopt_VertexBufferLayout* layout);

/*
 * Vertex transform
 *
 * These functions can be used to transform vertices from one coordinate system to another.
 * They are useful for implementing custom vertex transformations.
 */
void meshopt_transform(void* destination, const void* source, size_t count, size_t stride, const float* matrix);
void meshopt_transform_inplace(void* buffer, size_t count, size_t stride, const float* matrix);

/*
 * Vertex packing
 *
 * These functions can be used to pack and unpack vertices.
 * Packing vertices can reduce memory usage and improve rendering performance.
 */
void meshopt_pack_float(void* destination, const float* source, size_t count, size_t stride);
void meshopt_unpack_float(float* destination, const void* source, size_t count, size_t stride);

/*
 * Vertex cache optimization
 *
 * These functions can be used to optimize vertex cache utilization.
 * They reorder indices to improve the locality of vertex references.
 */
size_t meshopt_optimizeVertexCache(unsigned int* destination, const unsigned int* indices, size_t index_count, size_t vertex_count);
size_t meshopt_optimizeVertexCache_fifo(unsigned int* destination, const unsigned int* indices, size_t index_count, size_t vertex_count, unsigned int cache_size);
size_t meshopt_optimizeVertexCache_strip(unsigned int* destination, const unsigned int* indices, size_t index_count, size_t vertex_count);

/*
 * Overdraw optimization
 *
 * These functions can be used to optimize overdraw.
 * They reorder indices to reduce the number of pixels that are drawn multiple times.
 */
size_t meshopt_optimizeOverdraw(unsigned int* destination, const unsigned int* indices, size_t index_count, const float* vertex_positions, size_t vertex_count, size_t vertex_positions_stride, float threshold);
size_t meshopt_optimizeOverdraw_shaded(unsigned int* destination, const unsigned int* indices, size_t index_count, const float* vertex_positions, size_t vertex_count, size_t vertex_positions_stride, float threshold);

/*
 * Vertex fetch optimization
 *
 * These functions can be used to optimize vertex fetch performance.
 * They reorder vertices and indices to improve the locality of vertex references.
 */
size_t meshopt_optimizeVertexFetch(void* destination_vertex_buffer, unsigned int* destination_indices, const unsigned int* indices, size_t index_count, const void* vertex_buffer, size_t vertex_count, size_t vertex_size);
size_t meshopt_optimizeVertexFetch_remap(unsigned int* destination, const unsigned int* indices, size_t index_count, size_t vertex_count, const unsigned int* remap);

/*
 * Index buffer encoding
 *
 * These functions can be used to encode and decode index buffers.
 * Encoding index buffers can reduce memory usage and improve rendering performance.
 */
size_t meshopt_encodeIndexBuffer(unsigned char* buffer, size_t buffer_size, const unsigned int* indices, size_t index_count);
size_t meshopt_encodeIndexBuffer_bound(size_t index_count, size_t vertex_count);
int meshopt_decodeIndexBuffer(void* destination, size_t index_count, size_t index_size, const unsigned char* buffer, size_t buffer_size);

/*
 * Vertex buffer encoding
 *
 * These functions can be used to encode and decode vertex buffers.
 * Encoding vertex buffers can reduce memory usage and improve rendering performance.
 */
size_t meshopt_encodeVertexBuffer(unsigned char* buffer, size_t buffer_size, const void* vertex_buffer, size_t vertex_count, size_t vertex_size);
size_t meshopt_encodeVertexBuffer_bound(size_t vertex_count, size_t vertex_size);
int meshopt_decodeVertexBuffer(void* destination, size_t vertex_count, size_t vertex_size, const unsigned char* buffer, size_t buffer_size);

/*
 * Simplification
 *
 * These functions can be used to simplify meshes.
 * Simplification reduces the number of vertices and indices in a mesh.
 */
size_t meshopt_simplify(unsigned int* destination, const unsigned int* indices, size_t index_count, const float* vertex_positions, size_t vertex_count, size_t vertex_positions_stride, size_t target_index_count, float target_error, int lock_border);
size_t meshopt_simplify_sloppy(unsigned int* destination, const unsigned int* indices, size_t index_count, const float* vertex_positions, size_t vertex_count, size_t vertex_positions_stride, size_t target_index_count, float target_error);
size_t meshopt_simplifyWithAttributes(unsigned int* destination, const unsigned int* indices, size_t index_count, const void* vertex_data, size_t vertex_count, size_t vertex_stride, const struct meshopt_VertexAttribute* attributes, size_t attribute_count, const float* attribute_weights, size_t target_index_count, float target_error, int lock_border, const unsigned int* vertex_locks, size_t vertex_locks_count);
size_t meshopt_simplifyPoints(unsigned int* destination, const float* vertex_positions, size_t vertex_count, size_t vertex_positions_stride, size_t target_vertex_count);

/*
 * Stripify
 *
 * These functions can be used to convert triangle lists to triangle strips.
 * Triangle strips can reduce memory usage and improve rendering performance.
 */
size_t meshopt_stripify(unsigned int* destination, const unsigned int* indices, size_t index_count, size_t vertex_count, unsigned int restart_index);
size_t meshopt_stripify_bound(size_t index_count);
size_t meshopt_unstripify(unsigned int* destination, const unsigned int* indices, size_t index_count, unsigned int restart_index);
size_t meshopt_unstripify_bound(size_t index_count);

/*
 * Shadow index buffer generation
 *
 * These functions can be used to generate shadow index buffers.
 * Shadow index buffers are used for rendering shadows.
 */
size_t meshopt_shadowIndexBuffer(unsigned int* destination, const unsigned int* indices, size_t index_count, const float* vertex_positions, size_t vertex_count, size_t vertex_positions_stride, const float* light_pos, float r);
size_t meshopt_shadowIndexBuffer_bound(size_t index_count);

/*
 * Experimental: Quantization
 *
 * These functions can be used to quantize floating-point data.
 * Quantization can reduce memory usage and improve rendering performance.
 */
MESHOPTIMIZER_EXPERIMENTAL_API void meshopt_quantize_float(void* destination, const float* source, size_t count, size_t stride, int bits);
MESHOPTIMIZER_EXPERIMENTAL_API void meshopt_quantize_half(void* destination, const float* source, size_t count, size_t stride);
MESHOPTIMIZER_EXPERIMENTAL_API void meshopt_quantize_snorm(void* destination, const float* source, size_t count, size_t stride, int bits);

/*
 * Experimental: Spatial sorting
 *
 * These functions can be used to sort meshes spatially.
 * Spatial sorting can improve rendering performance by improving cache utilization.
 */
MESHOPTIMIZER_EXPERIMENTAL_API size_t meshopt_spatialSort(unsigned int* destination, const unsigned int* indices, size_t index_count, size_t vertex_count, const float* vertex_positions, size_t vertex_positions_stride);
MESHOPTIMIZER_EXPERIMENTAL_API size_t meshopt_spatialSort_remap(unsigned int* destination, const float* vertex_positions, size_t vertex_count, size_t vertex_positions_stride);

/*
 * Experimental: Scene hierarchy optimization
 *
 * These functions can be used to optimize scene hierarchies.
 * They reorder nodes to improve rendering performance.
 */
MESHOPTIMIZER_EXPERIMENTAL_API void meshopt_optimizeScene(unsigned int* destination_nodes, const unsigned int* node_parents, size_t node_count);

#endif /* MESHOPTIMIZER_H */

#ifdef __cplusplus
}
#endif

/*
 * Copyright (c) 2016-2023 Arseny Kapoulkine
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in all
 * copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 * SOFTWARE.
 */