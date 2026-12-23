/**
 * @file  pl_cobs.h
 * @brief Consistent Overhead Byte Stuffing (COBS).
 *
 * COBS encodes a message of any content into bytes other than 0x00, so that a 0x00 can mark the end
 * of the message in a byte stream. A message of up to 254 bytes becomes one byte longer, a larger
 * one by at most one byte per 254 bytes begun. Specification: S. Cheshire, M. Baker, "Consistent
 * Overhead Byte Stuffing", IEEE/ACM Transactions on Networking 7(2), 1999.
 *
 * Encoded data consists of blocks. The first byte of a block, the code, is the number of bytes in
 * the block, 1 to 255. A block stands for its data followed by a 0x00, except that no 0x00 follows
 * the last block and blocks with code 255.
 *
 *   message   11 22 00 33
 *   encoded   03 11 22 02 33
 *   stream    03 11 22 02 33 00
 *
 * The encoder generates the shortest form: no empty block follows a last block with code 255. The
 * decoder accepts both forms.
 *
 * COBS does not detect errors. A damaged encoding may decode to a different message; a message that
 * is sent over an unreliable medium must contain a checksum.
 *
 * The functions keep no state outside their arguments. An encoder or decoder object is used by one
 * context at a time. The execution time per byte is constant. Pointer arguments are checked by
 * assertions.
 */
#ifndef PL_COBS_H
#define PL_COBS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Byte that separates encoded messages in a stream. */
#define PL_COBS_DELIMITER 0x00u

/**
 * @brief Maximum encoded size of a message, without delimiter.
 *
 * Constant expression if the argument is one. The argument is evaluated more than once.
 *
 * @param len  Size of the message in bytes.
 */
#define PL_COBS_ENCODED_SIZE(len) ((len) + ((len) + 253u) / 254u + ((len) == 0u ? 1u : 0u))

/** @brief Status codes of the decoder functions. Errors are negative. */
typedef enum {
    PL_COBS_OK = 0,             /**< Message complete. */
    PL_COBS_PENDING = 1,        /**< All input used, no message completed. */
    PL_COBS_ERR_MALFORMED = -1, /**< Not a valid encoding. */
    PL_COBS_ERR_OVERFLOW = -2,  /**< The message is larger than the buffer. */
} pl_cobs_status_t;

/** @name Complete messages */
/** @{ */

/**
 * @brief Encodes a message.
 *
 * The delimiter is not written. The message may be located in the destination buffer if it starts
 * at least PL_COBS_ENCODED_SIZE(len) - len bytes after @p dst. Otherwise the buffers must not
 * overlap.
 *
 * @param dst   Destination. PL_COBS_ENCODED_SIZE(len) bytes are always sufficient.
 * @param size  Size of the destination in bytes.
 * @param src   Message. May be NULL if @p len is 0.
 * @param len   Size of the message in bytes.
 * @return Size of the encoded message, at least 1, or 0 if the destination is too small.
 */
size_t pl_cobs_encode(void *dst, size_t size, const void *src, size_t len);

/**
 * @brief Decodes a message.
 *
 * @param dst      Destination. May be equal to @p src, otherwise the buffers must not overlap.
 *                 @p len - 1 bytes are always sufficient.
 * @param size     Size of the destination in bytes.
 * @param src      Encoded message without delimiter. May be NULL if @p len is 0.
 * @param len      Size of the encoded message in bytes.
 * @param decoded  Size of the message in bytes, 0 in case of an error.
 * @retval PL_COBS_OK             Message decoded.
 * @retval PL_COBS_ERR_MALFORMED  Not a valid encoding: a block is incomplete, the input contains
 *                                0x00 or is empty.
 * @retval PL_COBS_ERR_OVERFLOW   The message is larger than the destination.
 */
pl_cobs_status_t pl_cobs_decode(void *dst, size_t size, const void *src, size_t len,
                                size_t *decoded);

/** @} */

/** @name Encoding in parts */
/** @{ */

/** @brief Encoder instance. All fields are private. */
typedef struct {
    uint8_t *buf;
    size_t   size;
    size_t   len;      /**< Bytes in use, including the code of the open block. */
    size_t   code;     /**< Index of the code of the open block. */
    bool     overflow; /**< The encoded message does not fit. */
} pl_cobs_encoder_t;

/**
 * @brief Starts a message.
 *
 * May be called at any time. An unfinished message is discarded.
 *
 * @param enc   Encoder instance.
 * @param buf   Destination for the encoded message.
 * @param size  Size of the destination in bytes.
 */
void pl_cobs_encoder_init(pl_cobs_encoder_t *enc, void *buf, size_t size);

/**
 * @brief Appends a byte to the message.
 *
 * If the destination is full, the byte is ignored and pl_cobs_encoder_finish() returns 0.
 *
 * @param enc   Encoder instance.
 * @param byte  Byte to append.
 */
void pl_cobs_encoder_put(pl_cobs_encoder_t *enc, uint8_t byte);

/**
 * @brief Appends a block of data to the message.
 *
 * If the destination is full, the data is ignored and pl_cobs_encoder_finish() returns 0.
 *
 * @param enc  Encoder instance.
 * @param src  Data to append. May be NULL if @p len is 0.
 * @param len  Size of the data in bytes.
 */
void pl_cobs_encoder_write(pl_cobs_encoder_t *enc, const void *src, size_t len);

/**
 * @brief Completes the message. The delimiter is not written.
 *
 * pl_cobs_encoder_init() starts the next message.
 *
 * @param enc  Encoder instance.
 * @return Size of the encoded message, at least 1, or 0 if the destination is too small.
 */
size_t pl_cobs_encoder_finish(pl_cobs_encoder_t *enc);

/** @} */

/** @name Decoding a stream */
/** @{ */

/**
 * @brief Decoder instance. All fields are private.
 *
 * Decodes a stream of messages, each followed by a delimiter. The stream may be divided at any
 * position. Consecutive delimiters are ignored. After an error, decoding continues with the message
 * that follows the next delimiter.
 */
typedef struct {
    uint8_t *buf;
    size_t   size;
    size_t   len;  /**< Bytes decoded. */
    uint8_t  code; /**< Code of the current block, 0 between messages. */
    uint8_t  left; /**< Data bytes missing in the current block. */
    bool     skip; /**< Input is discarded up to the next delimiter. */
} pl_cobs_decoder_t;

/**
 * @brief Initializes a decoder. The first byte of the stream is the start of a message.
 *
 * If the stream may start within a message, call pl_cobs_decoder_resync() next.
 *
 * @param dec   Decoder instance.
 * @param buf   Buffer for one decoded message.
 * @param size  Size of the buffer in bytes, the maximum size of a message.
 */
void pl_cobs_decoder_init(pl_cobs_decoder_t *dec, void *buf, size_t size);

/**
 * @brief Decodes a byte of the stream.
 *
 * Every message leads to one status other than PL_COBS_PENDING.
 *
 * @param dec   Decoder instance.
 * @param byte  Next byte.
 * @retval PL_COBS_OK             A message is complete. It is located in the buffer and remains
 *                                valid until the next byte is decoded. To keep it, continue with
 *                                another buffer by calling pl_cobs_decoder_init().
 * @retval PL_COBS_PENDING        No message completed.
 * @retval PL_COBS_ERR_MALFORMED  A message with an incomplete block was discarded.
 * @retval PL_COBS_ERR_OVERFLOW   The message is larger than the buffer. Reported when the buffer is
 *                                exceeded; the remaining bytes of the message are discarded.
 */
pl_cobs_status_t pl_cobs_decoder_put(pl_cobs_decoder_t *dec, uint8_t byte);

/**
 * @brief Decodes a block of the stream, up to the first status other than PL_COBS_PENDING.
 *
 * To decode a block completely, repeat the call with the remaining input until it returns
 * PL_COBS_PENDING:
 *
 * @code
 * do {
 *     status = pl_cobs_decoder_write(&dec, src, len, &used);
 *     src += used;
 *     len -= used;
 *     if (status == PL_COBS_OK) {
 *         process(buf, pl_cobs_decoder_len(&dec));
 *     }
 * } while (status != PL_COBS_PENDING);
 * @endcode
 *
 * @param dec   Decoder instance.
 * @param src   Input. May be NULL if @p len is 0.
 * @param len   Size of the input in bytes.
 * @param used  Number of input bytes decoded.
 * @return See pl_cobs_decoder_put(). PL_COBS_PENDING if the input was used completely.
 */
pl_cobs_status_t pl_cobs_decoder_write(pl_cobs_decoder_t *dec, const void *src, size_t len,
                                       size_t *used);

/**
 * @brief Returns the size of the message reported by the last PL_COBS_OK.
 *
 * @param dec  Decoder instance.
 * @return Size in bytes. Not specified after any other status.
 */
size_t pl_cobs_decoder_len(const pl_cobs_decoder_t *dec);

/**
 * @brief Discards the input up to and including the next delimiter.
 *
 * For a stream that is received from an unknown position, or after a loss of input data.
 *
 * @param dec  Decoder instance.
 */
void pl_cobs_decoder_resync(pl_cobs_decoder_t *dec);

/** @} */

#ifdef __cplusplus
}
#endif

#endif /* PL_COBS_H */
