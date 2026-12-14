//
//  IrisSlideCore.hpp
//  Iris
//
//  Created by Ryan Landvater on 10/14/23.
//


#ifndef IrisSlideCore_h
#define IrisSlideCore_h
#include <string>

#include "IrisSlideTypes.hpp"

namespace   IrisSlide {
IRIS_EXPORT Version get_codec_version       () noexcept;

//  ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~ //
//      Compression Context                                                 //
//  ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~ //

/// Create a default compression context (see Iris Codex Context description).
IRIS_EXPORT Context create_context          () noexcept;

/// Create a IrisSlide Context that is responsible for decoding an Iris encoded file.
IRIS_EXPORT Context create_context          (const ContextCreateInfo&) noexcept;

//  ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~ //
//      Slide File Access                                                   //
//  ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~ //

/// Check basic file header signatures to see if it is an Iris Slide File
IRIS_EXPORT Result is_iris_slide_file       (const std::string& file_path) noexcept;

/// Validate a slide file encoded by Iris Slide
IRIS_EXPORT Result validate_slide           (const SlideOpenInfo&) noexcept;

/// Open an IrisSlide encoded slide file
IRIS_EXPORT Slide open_slide                (const SlideOpenInfo&) noexcept;

/// Pull the slide extent from a valid Iris Slide File
IRIS_EXPORT Result get_slide_info           (const Slide&, SlideInfo&) noexcept;

/// Retrieve a slide tile pixel array
IRIS_EXPORT Buffer read_slide_tile          (const SlideTileReadInfo&) noexcept;

/// Retrieve information about an associatiated slide image with a specific tag
IRIS_EXPORT Result get_associated_image_info(const Slide&, AssociatedImageInfo&) noexcept;

/// Retrieve a slide associated image, if present
IRIS_EXPORT Buffer read_associated_image    (const AssociatedImageReadInfo&) noexcept;

/// Add an annotation to a slide object
IRIS_EXPORT Result annotate_slide           (const Annotation&) noexcept;

/// Return a list of slide annotation names
IRIS_EXPORT Result get_slide_annotations    (const Slide&, Annotations&) noexcept;

//  ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~ //
//      Slide Temporary Cache                                               //
//  ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~ //

/// Create a cache / temporary codec slide file for stashing image data
IRIS_EXPORT Cache create_cache              (const CacheCreateInfo&) noexcept;

/// Read data from a Iris File Cache disk entry. It can be returned via decompression or simply copied from disk.
IRIS_EXPORT Buffer read_cache_entry         (const SlideTileReadInfo&) noexcept;

/// Write data into a Iris File Cache disk entry. It can be compressed to disk or simply copied in a bytestream form.
IRIS_EXPORT Result cache_store_entry        (const CacheStoreInfo&) noexcept;

}
#endif /* IrisSlideCore_h */
