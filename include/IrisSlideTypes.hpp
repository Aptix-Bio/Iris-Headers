/**
 * @file IrisSlideTypes.hpp
 * @author Ryan Landvater (RyanLandvater@gmail.com)
 * @brief  Iris Slide C++ Types Predeclarations
 * @version 2025.1.0
 * @date 2024-01-9
 * @copyright Copyright (c) 2022-25 Ryan Landvater
 *
 * Iris Slide: the slide file decoder and encoder
 * Part of the Iris Whole Slide Imaging Project
 *
 * Codec elements are defined here for use  in the implementation of the
 * Iris Slide for GPU optimized decompression routines and to allow for
 * integration of decompression pipelines with the Iris Core viewer engine.
 *
 * The codec can be optionally used outside of / without the core engine
 * for non-Iris implementations that still wish access to the compression
 * and (or) .iris file extension structure
 *
 * Use of Iris Slide and the Iris File Extension (.iris) specification follows the
 * CC BY-ND 4.0 License outlined in the Iris Digital Slide Extension File Structure Techinical Specification
 * https://creativecommons.org/licenses/by-nd/4.0/
 *
 */

#ifndef IrisSlideTypes_h
#define IrisSlideTypes_h
// Codec types rely upon the Iris Core types
// and the Core types header must be included.
#include <cstdint>
#include <string>
#include "IrisTypes.hpp"
#include "IrisFileTypes.hpp"
namespace   Iris {
using       Instance        = std::shared_ptr<struct Instance_t>;
using       Device          = std::shared_ptr<struct Device_t>;
using       Queue           = std::shared_ptr<struct Queue_t>;
} // END IRIS CORE PREDECLARATIONS

namespace IrisSlide {
/**
 * @brief Why a codec call failed: the code of every failure Result the codec
 * returns, under `Iris::Domain::IRIS_SLIDE`, read back with
 * `result.code_as<IrisSlide::SlideError>()`. The message carries the offending
 * value. A failure IFE reports while the codec reads a file keeps IFE's own
 * domain and code (`Iris::File::FileError`).
 */
enum class SlideError : std::uint32_t {
    FILE_NOT_OPENED,                ///< the file could not be mapped or opened
    SLIDE_INFO_UNREADABLE,          ///< the slide's extent and metadata could not be read
    ASSOCIATED_IMAGE_UNREADABLE,    ///< an associated image's description could not be read
    ANNOTATION_NOT_WRITTEN,         ///< an annotation could not be added to the slide
    ANNOTATIONS_UNREADABLE,         ///< the slide's annotations could not be listed
    ANNOTATION_WRITE_UNSUPPORTED,   ///< writing an annotation to an open slide is not implemented
    ENCODER_FAILED,                 ///< the encoder stopped; the message says why
    ENCODER_NO_TILES,               ///< an active encoder is tracking no tiles
    ENCODER_SHUT_DOWN,              ///< the encoder is shut down and cannot be reset
    ENCODER_ALREADY_FAILED,         ///< the encoder had already stopped with an error
    ENCODER_STATUS_UNKNOWN,         ///< the encoder's status is not one this build knows
    REMOTE_NOT_IRIS_FILE,           ///< a hosted file is too short to be an Iris file
    REMOTE_RANGES_UNSUPPORTED,      ///< the host does not serve ranged reads
    REMOTE_FETCH_FAILED,            ///< the hosted file's blocks could not be fetched
    REMOTE_VALIDATION_FAILED,       ///< a hosted file's block failed validation
    // RTM Format_09
    TILE_UNREADABLE,                ///< a tile could not be read or decoded; the message says which and why
};
/**
 * @brief Compression Context used for performing CPU/GPU image codec implementations
 * 
 * The context provides a centrally accessible wrapper around image compression codecs that
 * exist on the CPU or that may exist on the GPU in the form of hardware decoders 
 * or the Iris Slide compression system. The context may be created using Iris GPU Vulkan
 * instance and device wrappers for direct pipeline integration with a rendering system.
 */
using       Context         = std::shared_ptr<class Context_t>;

/**
 * @brief Iris-encoded slide convenience wrapper. This CANNOT wrap other
 * file types (such as OpenSlide files).
 * 
 */
using       Slide           = std::shared_ptr<class Slide_t>;

/**
 * @brief Local temporary WSI file cache with a variety of uses. See description.
 * 
 * The Cache is a multi-purpose IFE structured temporary file. It is not linked 
 * with the underlying OS to ensure complete resource recycling if there's ever a
 * program crash. Data may be dumped into a cache in either a compressed or decompressed
 * form. For example, a cache may be set as CACHE_ENCODING_JPEG and raw data can 
 * be put into the cache using CACHE_ACCESS_COMPRESS_TILE for pixel data or 
 * CACHE_ACCESS_DIRECT_NO_CODEC for already compressed byte streams (say from a server).
 * Regardless, either may be accessed with CACHE_ACCESS_DECOMPRESS_TILE to get
 * pixel data. 
 * 
 * WARNING: It is up to you to ensure the byte stream type matches the CACHE_ACCESS
 * flag when writing to the cache.  
 */
using       Cache           = std::shared_ptr<class Cache_t>;


// Additional types
using       Version         = Iris::Version;
using       Result          = Iris::Result;
using       Buffer          = Iris::Buffer;
using       Extent          = Iris::Extent;
using       Format          = Iris::Format;
using       AnnotationTypes = Iris::AnnotationTypes;
using       Annotation      = Iris::Annotation;
using       Annotations     = Iris::Annotations;
using       AnnotationGroup = Iris::AnnotationGroup;
using       BYTE            = Iris::BYTE;
using       Mutex           = std::mutex;
// RTM Format_08 (decided 2026-11-28): the file vocabulary lives in
// IrisFileTypes.hpp, namespace Iris. These names alias it, and the using-enum
// declarations keep each enumerator resolving under IrisSlide, so a consumer
// naming IrisSlide::TILE_ENCODING_JPEG builds unchanged until it moves.
using       Offset          = Iris::Offset;
using       Size            = Iris::Size;
using       Encoding        = Iris::Encoding;
using       MetadataType    = Iris::MetadataType;
using       Attributes      = Iris::Attributes;
using       ImageEncoding   = Iris::ImageEncoding;
using       ImageOrientation = Iris::ImageOrientation;
using       Metadata        = Iris::Metadata;
using       AssociatedImageInfo = Iris::AssociatedImageInfo;
using enum  Iris::Encoding;
using enum  Iris::MetadataType;
using enum  Iris::ImageEncoding;
using enum  Iris::ImageOrientation;
struct IRIS_EXPORT ContextCreateInfo {
    Iris::Device    device                  = nullptr;
};
struct IRIS_EXPORT Image {
    using           Orientation             = ImageOrientation;
    std::string     title;
    Buffer          bytes                   = nullptr;
    uint32_t        width                   = 0;
    uint32_t        height                  = 0;
    Format          format                  = Iris::FORMAT_UNDEFINED;
    Orientation     orientation             = ORIENTATION_0;
};

/// Information needed to open a local Iris Encoded (.iris) file with optional defaults assigned.
struct IRIS_EXPORT SlideOpenInfo {
    std::string     filePath;
    Context         context                 = nullptr;
    bool            writeAccess             = false;
};

/// Iris Encoded File (.iris) metadata information
struct IRIS_EXPORT SlideInfo {
    Format          format                  = Iris::FORMAT_UNDEFINED;
    Encoding        encoding                = TILE_ENCODING_UNDEFINED;
    Extent          extent;
    Metadata        metadata;
};
struct IRIS_EXPORT SlideTileReadInfo {
    Slide           slide                   = NULL;
    uint32_t        layerIndex              = 0;
    uint32_t        tileIndex               = 0;
    Buffer          optionalDestination     = NULL;
    Format          desiredFormat           = Iris::FORMAT_R8G8B8A8;
};
struct IRIS_EXPORT AssociatedImageReadInfo {
    Slide           slide                   = NULL;
    std::string     imageLabel;
    Buffer          optionalDestination     = NULL;
    Format          desiredFormat           = Iris::FORMAT_R8G8B8A8;
};
// MARK: - CACHE TYPE DEFINITIONS
enum IRIS_EXPORT CacheEncoding : uint8_t {
    CACHE_ENCODING_UNDEFINED                = 0,
    CACHE_ENCODING_IRIS                     = TILE_ENCODING_IRIS,
    CACHE_ENCODING_JPEG                     = TILE_ENCODING_JPEG,
    CACHE_ENCODING_AV1                      = TILE_ENCODING_AV1,
    CACHE_ENCODING_LZ,
    CACHE_ENCODING_NO_COMPRESSION
};
enum IRIS_EXPORT CacheDataAccess {
    CACHE_ACCESS_COMPRESS_TILE              = 0, /* Apply codec to compress tile bytes */
    CACHE_ACCESS_DECOMPRESS_TILE            = 0, /* Apply codec to decompress tile bytes */
    CACHE_ACCESS_DIRECT_NO_CODEC            = 1, /* Do not apply any compression codec */
};
struct IRIS_EXPORT CacheCreateInfo {
    bool            unlink                  = true; /* Unlink to automatically free on close*/
    Context         context                 = nullptr;
    CacheEncoding   encodingType            = CACHE_ENCODING_UNDEFINED;
};
struct IRIS_EXPORT CacheTileReadInfo {
    Cache           cache                   = NULL;
    uint32_t        layerIndex              = 0;
    uint32_t        tileIndex               = 0;
    Buffer          optionalDestination     = NULL;
    Format          desiredFormat           = Iris::FORMAT_R8G8B8A8;
    CacheDataAccess accessType              = CACHE_ACCESS_DECOMPRESS_TILE;
};
struct IRIS_EXPORT CacheStoreInfo {
    Cache           cache                   = NULL;
    uint32_t        layerIndex              = 0;
    uint32_t        tileIndex               = 0;
    Buffer          source                  = NULL;
    CacheDataAccess accessType              = CACHE_ACCESS_COMPRESS_TILE;
};

} // END IRIS SLIDE NAMESPACE
#endif /* IrisSlideTypes_h */
